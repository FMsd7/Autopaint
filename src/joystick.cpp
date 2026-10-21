#include "joystick.h"

#include <Arduino.h>
#include "config.h"

namespace {

bool pressed(uint8_t pin) {
  return digitalRead(pin) == LOW;
}

// +1 if only the positive switch is pressed, -1 if only the negative one,
// 0 if neither or both.
float axisDirection(uint8_t negativePin, uint8_t positivePin, bool invert) {
  float direction = (float)pressed(positivePin) - (float)pressed(negativePin);
  return invert ? -direction : direction;
}

}  // namespace

void joystickBegin() {
  pinMode(JOY_LEFT_PIN, INPUT_PULLUP);
  pinMode(JOY_RIGHT_PIN, INPUT_PULLUP);
  pinMode(JOY_DOWN_PIN, INPUT_PULLUP);
  pinMode(JOY_UP_PIN, INPUT_PULLUP);
}

float joystickX() {
  return axisDirection(JOY_LEFT_PIN, JOY_RIGHT_PIN, JOY_X_INVERT);
}

float joystickY() {
  return axisDirection(JOY_DOWN_PIN, JOY_UP_PIN, JOY_Y_INVERT);
}
