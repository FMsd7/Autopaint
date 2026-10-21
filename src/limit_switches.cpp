#include "limit_switches.h"

#include <Arduino.h>
#include "config.h"

void limitSwitchesBegin() {
  pinMode(X_LIMIT_PIN, INPUT_PULLUP);
  pinMode(Y_LIMIT_PIN, INPUT_PULLUP);
}

bool xLimitPressed() {
  return digitalRead(X_LIMIT_PIN) == LOW;
}

bool yLimitPressed() {
  return digitalRead(Y_LIMIT_PIN) == LOW;
}
