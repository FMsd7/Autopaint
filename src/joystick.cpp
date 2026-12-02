#include "joystick.h"

#include <Arduino.h>
#include "config.h"

namespace {

// True while a switch is pressed (LOW)
bool pressed(uint8_t pin) {
  return digitalRead(pin) == LOW;
}

// Combine two opposite switches into -1, 0, or +1
float axisDirection(uint8_t negativePin, uint8_t positivePin, bool invert) {
  float direction = (float)pressed(positivePin) - (float)pressed(negativePin);
  return invert ? -direction : direction;
}

}  // namespace

// Set up the joystick pins with pull-ups
void joystickBegin() {
  pinMode(JOY_LEFT_PIN, INPUT_PULLUP);
  pinMode(JOY_RIGHT_PIN, INPUT_PULLUP);
  pinMode(JOY_DOWN_PIN, INPUT_PULLUP);
  pinMode(JOY_UP_PIN, INPUT_PULLUP);
}

// Read the X direction
float joystickX() {
  return axisDirection(JOY_LEFT_PIN, JOY_RIGHT_PIN, JOY_X_INVERT);
}

// Read the Y direction
float joystickY() {
  return axisDirection(JOY_DOWN_PIN, JOY_UP_PIN, JOY_Y_INVERT);
}
