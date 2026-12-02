#include "servo_z.h"

#include <Arduino.h>
#include <Servo.h>
#include "config.h"

namespace {

Servo zServo;
uint8_t angle = SERVO_UP_DEG;
unsigned long lastStepMs = 0;

}  // namespace

// Set up the buttons and servo, and lift the brush
void servoZBegin() {
  pinMode(Z_UP_BUTTON_PIN, INPUT_PULLUP);
  pinMode(Z_DOWN_BUTTON_PIN, INPUT_PULLUP);
  zServo.attach(Z_SERVO_PIN);
  zServo.write(angle);
}

// While one Z button is held, move the servo 1 degree toward that button's limit
void servoZUpdate() {
  if (millis() - lastStepMs < SERVO_STEP_MS) {
    return;
  }
  lastStepMs = millis();

  bool upPressed = digitalRead(Z_UP_BUTTON_PIN) == LOW;
  bool downPressed = digitalRead(Z_DOWN_BUTTON_PIN) == LOW;

  // Do nothing if neither or both buttons are pressed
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

// Current servo angle
uint8_t servoZAngle() {
  return angle;
}
