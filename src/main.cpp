// AutoPaint firmware: lift the servo, home X/Y, then drive with the joystick.

#include <Arduino.h>
#include "config.h"
#include "joystick.h"
#include "limit_switches.h"
#include "motion.h"
#include "servo_z.h"

namespace {

// Operating modes, in order
enum class Mode : uint8_t { ServoHoming, Homing, Jog };

Mode mode = Mode::ServoHoming;
unsigned long servoHomeStartMs = 0;
unsigned long lastJoyMs = 0;

}  // namespace

// Set up all subsystems and start lifting the servo
void setup() {
  Serial.begin(SERIAL_BAUD);

  limitSwitchesBegin();
  joystickBegin();
  servoZBegin();
  motionBegin();

  Serial.println(F("AutoPaint: lifting servo..."));
  servoHomeStartMs = millis();
}

void loop() {
  motionUpdate();

  switch (mode) {
    // Wait for the servo to lift the brush, then start homing
    case Mode::ServoHoming:
      if (millis() - servoHomeStartMs >= SERVO_HOME_WAIT_MS) {
        mode = Mode::Homing;
        Serial.println(F("Servo up. Homing X/Y..."));
        motionStartHoming();
      }
      break;

    // Home X/Y; Z buttons are active
    case Mode::Homing:
      servoZUpdate();
      if (motionIsHomed()) {
        mode = Mode::Jog;
        Serial.println(F("Homed. Joystick control active."));
      }
      break;

    // Normal operation: joystick drives X/Y, buttons drive Z
    case Mode::Jog:
      servoZUpdate();
      if (millis() - lastJoyMs >= JOY_POLL_MS) {
        lastJoyMs = millis();
        motionSetVelocity(joystickX(), joystickY());
      }
      break;
  }
}
