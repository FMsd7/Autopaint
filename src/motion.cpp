#include "motion.h"

#include <Arduino.h>
#include <AccelStepper.h>
#include "config.h"
#include "limit_switches.h"

namespace {

enum class AxisState : uint8_t { Idle, HomingSeek, HomingBackoff, Ready, Failed };

// Everything one axis needs. Speeds are in steps/s, positions in steps,
// with 0 at the home position (just off the limit switch).
struct Axis {
  AccelStepper &stepper;
  const long travelSteps;
  const float maxSpeed;
  const float accel;
  const float homingSpeed;
  const long backoffSteps;
  const long homingMaxSteps;
  bool (*const limitPressed)();
  AxisState state;
  float targetSpeed;
  float currentSpeed;
};

AccelStepper xStepper(AccelStepper::DRIVER, X_STEP_PIN, X_DIR_PIN);
AccelStepper yStepper(AccelStepper::DRIVER, Y_STEP_PIN, Y_DIR_PIN);

Axis xAxis = {xStepper, X_TRAVEL_STEPS, X_MAX_SPEED_STEPS_S, X_ACCEL_STEPS_S2, X_HOMING_STEPS_S,
              X_HOMING_BACKOFF_STEPS, X_HOMING_MAX_STEPS, xLimitPressed,
              AxisState::Idle, 0.0f, 0.0f};
Axis yAxis = {yStepper, Y_TRAVEL_STEPS, Y_MAX_SPEED_STEPS_S, Y_ACCEL_STEPS_S2, Y_HOMING_STEPS_S,
              Y_HOMING_BACKOFF_STEPS, Y_HOMING_MAX_STEPS, yLimitPressed,
              AxisState::Idle, 0.0f, 0.0f};

Axis *const axes[] = {&xAxis, &yAxis};

unsigned long lastRampMs = 0;

void setDriversEnabled(bool enabled) {
  digitalWrite(STEPPER_EN_PIN, enabled ? LOW : HIGH);   // A4988 ENABLE is active LOW
}

void stopAxis(Axis &a) {
  a.targetSpeed = 0.0f;
  a.currentSpeed = 0.0f;
  a.stepper.setSpeed(0.0f);
}

// Move currentSpeed toward targetSpeed by at most accel * dt, and never faster
// than the axis can stop from before reaching either end of travel (v^2 = 2ad).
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

void updateAxis(Axis &a, bool doRamp, float dtS) {
  switch (a.state) {
    case AxisState::HomingSeek:
      if (a.limitPressed()) {
        a.stepper.setCurrentPosition(0);
        a.stepper.setSpeed(a.homingSpeed);   // back off the switch
        a.state = AxisState::HomingBackoff;
      } else if (a.stepper.currentPosition() <= -a.homingMaxSteps) {
        a.state = AxisState::Failed;         // went past full travel without finding the switch
      } else {
        a.stepper.runSpeed();
      }
      break;

    case AxisState::HomingBackoff:
      if (a.stepper.currentPosition() >= a.backoffSteps) {
        a.stepper.setCurrentPosition(0);     // this spot is home
        stopAxis(a);
        a.state = AxisState::Ready;
      } else {
        a.stepper.runSpeed();
      }
      break;

    case AxisState::Ready: {
      if (doRamp) {
        rampSpeed(a, dtS);
      }
      // Hard stop as a backstop to the ramp's soft limits.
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
    case AxisState::Failed:
      break;
  }
}

}  // namespace

void motionBegin() {
  digitalWrite(STEPPER_EN_PIN, HIGH);   // set HIGH before OUTPUT so drivers never blip on
  pinMode(STEPPER_EN_PIN, OUTPUT);

  xStepper.setPinsInverted(X_DIR_INVERT, false, false);
  yStepper.setPinsInverted(Y_DIR_INVERT, false, false);

  for (Axis *a : axes) {
    a->stepper.setMaxSpeed(max(a->maxSpeed, a->homingSpeed));
  }
}

void motionStartHoming() {
  for (Axis *a : axes) {
    stopAxis(*a);
    a->stepper.setCurrentPosition(0);
    a->stepper.setSpeed(-a->homingSpeed);   // toward the limit switch
    a->state = AxisState::HomingSeek;
  }
  setDriversEnabled(true);
}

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

  // If either axis fails, stop everything and cut motor power.
  if (motionHomingFailed()) {
    for (Axis *a : axes) {
      stopAxis(*a);
      a->state = AxisState::Failed;
    }
    setDriversEnabled(false);
  }
}

bool motionIsHomed() {
  return xAxis.state == AxisState::Ready && yAxis.state == AxisState::Ready;
}

bool motionHomingFailed() {
  return xAxis.state == AxisState::Failed || yAxis.state == AxisState::Failed;
}

void motionSetVelocity(float xFraction, float yFraction) {
  if (!motionIsHomed()) {
    return;
  }
  xAxis.targetSpeed = constrain(xFraction, -1.0f, 1.0f) * xAxis.maxSpeed;
  yAxis.targetSpeed = constrain(yFraction, -1.0f, 1.0f) * yAxis.maxSpeed;
}
