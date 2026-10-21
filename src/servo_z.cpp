#include "servo_z.h"

#include <Arduino.h>
#include <Servo.h>
#include "config.h"

namespace {

Servo zServo;
uint8_t angle = SERVO_UP_DEG;
unsigned long lastStepMs = 0;

}  // namespace

void servoZBegin() {
  pinMode(Z_UP_BUTTON_PIN, INPUT_PULLUP);
  pinMode(Z_DOWN_BUTTON_PIN, INPUT_PULLUP);
  zServo.attach(Z_SERVO_PIN);
  zServo.write(angle);   // start with the brush lifted
}

void servoZUpdate() {
  if (millis() - lastStepMs < SERVO_STEP_MS) {
    return;
  }
  lastStepMs = millis();

  bool upPressed = digitalRead(Z_UP_BUTTON_PIN) == LOW;
  bool downPressed = digitalRead(Z_DOWN_BUTTON_PIN) == LOW;

  // Ignore both pressed at once. Moving toward a limit stops there, so the
  // angle never leaves the range (works whichever limit is the larger angle).
  if (upPressed == downPressed) {
    return;
  }
  uint8_t target = upPressed ? SERVO_UP_DEG : SERVO_DOWN_DEG;
  if (angle == target) {
    return;
  }
  angle += (angle < target) ? 1 : -1;
  zServo.write(angle);
}

uint8_t servoZAngle() {
  return angle;
}
