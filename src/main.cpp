// AutoPaint firmware: home X/Y on power-up, then drive with the joystick.
// Z-UP / Z-DOWN buttons lift and lower the brush at any time.

#include <Arduino.h>
#include "config.h"
#include "joystick.h"
#include "limit_switches.h"
#include "motion.h"
#include "servo_z.h"

namespace {

enum class Mode : uint8_t { Homing, Jog, Fault };

Mode mode = Mode::Homing;
unsigned long lastJoyMs = 0;

}  // namespace

void setup() {
  Serial.begin(SERIAL_BAUD);

  limitSwitchesBegin();
  joystickBegin();
  servoZBegin();
  motionBegin();

  Serial.println(F("AutoPaint: homing..."));
  motionStartHoming();
}

void loop() {
  motionUpdate();
  servoZUpdate();

  switch (mode) {
    case Mode::Homing:
      if (motionHomingFailed()) {
        mode = Mode::Fault;
        Serial.println(F("Homing FAILED: switch not found. Motors off. Check wiring/DIR_INVERT, then reset."));
      } else if (motionIsHomed()) {
        mode = Mode::Jog;
        Serial.println(F("Homed. Joystick control active."));
      }
      break;

    case Mode::Jog:
      if (millis() - lastJoyMs >= JOY_POLL_MS) {
        lastJoyMs = millis();
        motionSetVelocity(joystickX(), joystickY());
      }
      break;

    case Mode::Fault:
      break;
  }
}
