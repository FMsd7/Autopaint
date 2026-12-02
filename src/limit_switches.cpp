#include "limit_switches.h"

#include <Arduino.h>
#include "config.h"

// Set up the switch pins with pull-ups
void limitSwitchesBegin() {
  pinMode(X_LIMIT_PIN, INPUT_PULLUP);
  pinMode(Y_LIMIT_PIN, INPUT_PULLUP);
}

// Read the X switch (LOW = pressed)
bool xLimitPressed() {
  return digitalRead(X_LIMIT_PIN) == LOW;
}

// Read the Y switch (LOW = pressed)
bool yLimitPressed() {
  return digitalRead(Y_LIMIT_PIN) == LOW;
}
