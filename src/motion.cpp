#include "motion.h"

#include <Arduino.h>
#include <AccelStepper.h>
#include "config.h"
#include "limit_switches.h"

namespace {

// Axis states, in order
enum class AxisState : uint8_t { Idle, HomingSeek, HomingBackoff, Ready };

// Settings and state for one axis (speeds in steps/s, positions in steps, 0 = home)
struct Axis {
  AccelStepper &stepper;
  const long travelSteps;
  const float maxSpeed;
  const float accel;
  const float homingSpeed;
  const long backoffSteps;
  bool (*const limitPressed)();
  AxisState state;
  float targetSpeed;
  float currentSpeed;
};

// Stepper drivers and axes
AccelStepper xStepper(AccelStepper::DRIVER, X_STEP_PIN, X_DIR_PIN);
AccelStepper yStepper(AccelStepper::DRIVER, Y_STEP_PIN, Y_DIR_PIN);

Axis xAxis = {xStepper, X_TRAVEL_STEPS, X_MAX_SPEED_STEPS_S, X_ACCEL_STEPS_S2, X_HOMING_STEPS_S,
              X_HOMING_BACKOFF_STEPS, xLimitPressed,
              AxisState::Idle, 0.0f, 0.0f};
Axis yAxis = {yStepper, Y_TRAVEL_STEPS, Y_MAX_SPEED_STEPS_S, Y_ACCEL_STEPS_S2, Y_HOMING_STEPS_S,
              Y_HOMING_BACKOFF_STEPS, yLimitPressed,
              AxisState::Idle, 0.0f, 0.0f};

Axis *const axes[] = {&xAxis, &yAxis};

unsigned long lastRampMs = 0;

// Turn both drivers on or off (enable pin is active LOW)
void setDriversEnabled(bool enabled) {
  digitalWrite(STEPPER_EN_PIN, enabled ? LOW : HIGH);
}

// Stop an axis immediately
void stopAxis(Axis &a) {
  a.targetSpeed = 0.0f;
  a.currentSpeed = 0.0f;
  a.stepper.setSpeed(0.0f);
}

// Accelerate toward the target speed, slowing down near either end of travel
void rampSpeed(Axis &a, float dtS) {
  long pos = a.stepper.currentPosition();
  float target = a.targetSpeed;

  if (target > 0.0f) {
    float room = max(0L, a.travelSteps - pos);
    target = min(target, sqrtf(2.0f * a.accel * room));
  } else if (target < 0.0f) {
    float room = max(0L, pos);
    target = max(target, -sqrtf(2.0f * a.accel * room));
  }

  float maxChange = a.accel * dtS;
  a.currentSpeed += constrain(target - a.currentSpeed, -maxChange, maxChange);
  a.stepper.setSpeed(a.currentSpeed);
}

// Run one axis according to its state
void updateAxis(Axis &a, bool doRamp, float dtS) {
  switch (a.state) {
    // Move toward the limit switch until it is pressed
    case AxisState::HomingSeek:
      if (a.limitPressed()) {
        a.stepper.setCurrentPosition(0);
        a.stepper.setSpeed(a.homingSpeed);
        a.state = AxisState::HomingBackoff;
      } else {
        a.stepper.runSpeed();
      }
      break;

    // Move off the switch, then set this spot as home
    case AxisState::HomingBackoff:
      if (a.stepper.currentPosition() >= a.backoffSteps) {
        a.stepper.setCurrentPosition(0);
        stopAxis(a);
        a.state = AxisState::Ready;
      } else {
        a.stepper.runSpeed();
      }
      break;

    // Normal operation: follow the joystick within the travel limits
    case AxisState::Ready: {
      if (doRamp) {
        rampSpeed(a, dtS);
      }
      long pos = a.stepper.currentPosition();
      bool blockedLow = a.currentSpeed < 0.0f && (pos <= 0 || a.limitPressed());
      bool blockedHigh = a.currentSpeed > 0.0f && pos >= a.travelSteps;
      if (blockedLow || blockedHigh) {
        stopAxis(a);
      } else {
        a.stepper.runSpeed();
      }
      break;
    }

    case AxisState::Idle:
      break;
  }
}

}  // namespace

// Set up the enable pin and motor directions (drivers start off)
void motionBegin() {
  digitalWrite(STEPPER_EN_PIN, HIGH);
  pinMode(STEPPER_EN_PIN, OUTPUT);

  xStepper.setPinsInverted(X_DIR_INVERT, false, false);
  yStepper.setPinsInverted(Y_DIR_INVERT, false, false);

  for (Axis *a : axes) {
    a->stepper.setMaxSpeed(max(a->maxSpeed, a->homingSpeed));
  }
}

// Start both axes moving toward their limit switches
void motionStartHoming() {
  for (Axis *a : axes) {
    stopAxis(*a);
    a->stepper.setCurrentPosition(0);
    a->stepper.setSpeed(-a->homingSpeed);
    a->state = AxisState::HomingSeek;
  }
  setDriversEnabled(true);
}

// Update both axes; speed ramping runs every MOTION_UPDATE_MS
void motionUpdate() {
  unsigned long now = millis();
  bool doRamp = now - lastRampMs >= MOTION_UPDATE_MS;
  float dtS = 0.0f;
  if (doRamp) {
    dtS = (now - lastRampMs) / MS_PER_S;
    lastRampMs = now;
  }

  for (Axis *a : axes) {
    updateAxis(*a, doRamp, dtS);
  }
}

// True once both axes are homed
bool motionIsHomed() {
  return xAxis.state == AxisState::Ready && yAxis.state == AxisState::Ready;
}

// Set target speeds (ignored until homed)
void motionSetVelocity(float xFraction, float yFraction) {
  if (!motionIsHomed()) {
    return;
  }
  xAxis.targetSpeed = constrain(xFraction, -1.0f, 1.0f) * xAxis.maxSpeed;
  yAxis.targetSpeed = constrain(yFraction, -1.0f, 1.0f) * yAxis.maxSpeed;
}
