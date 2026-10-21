// Hardware bench test: checks wiring and helps measure TBD values.
// Uses only config.h (not the firmware modules), so it tests the hardware on its own.
//
//   Upload:  pio run -e bench -t upload
//   Monitor: pio device monitor -e bench     (keys are sent as you type them)

#include <Arduino.h>
#include <AccelStepper.h>
#include <Servo.h>
#include "config.h"

namespace {

AccelStepper xStepper(AccelStepper::DRIVER, X_STEP_PIN, X_DIR_PIN);
AccelStepper yStepper(AccelStepper::DRIVER, Y_STEP_PIN, Y_DIR_PIN);
Servo zServo;

bool motorsEnabled = false;
bool printInputs = true;
unsigned long lastPrintMs = 0;
uint8_t servoAngle = SERVO_UP_DEG;
unsigned long lastServoStepMs = 0;

bool pressed(uint8_t pin) {
  return digitalRead(pin) == LOW;
}

void setMotorsEnabled(bool on) {
  motorsEnabled = on;
  digitalWrite(STEPPER_EN_PIN, on ? LOW : HIGH);   // A4988 ENABLE is active LOW
  Serial.println(on ? F("Motors ENABLED") : F("Motors disabled"));
}

void jog(AccelStepper &stepper, float stepsPerMm, float mm) {
  if (!motorsEnabled) {
    Serial.println(F("Motors are disabled - press e first"));
    return;
  }
  stepper.move((long)(mm * stepsPerMm));
}

// Halt a jog immediately if it is heading into a pressed limit switch.
void stopAtLimit(AccelStepper &stepper, uint8_t limitPin) {
  if (stepper.distanceToGo() < 0 && pressed(limitPin)) {
    stepper.setCurrentPosition(stepper.currentPosition());
    Serial.println(F("Limit switch hit - jog stopped"));
  }
}

void setServo(uint8_t deg) {
  servoAngle = deg;
  zServo.write(servoAngle);
}

// While a Z button is held, step the servo 1 deg toward that button's limit.
void updateServoButtons() {
  if (millis() - lastServoStepMs < SERVO_STEP_MS) {
    return;
  }
  lastServoStepMs = millis();

  bool upPressed = pressed(Z_UP_BUTTON_PIN);
  bool downPressed = pressed(Z_DOWN_BUTTON_PIN);
  if (upPressed == downPressed) {
    return;
  }
  uint8_t target = upPressed ? SERVO_UP_DEG : SERVO_DOWN_DEG;
  if (servoAngle != target) {
    setServo(servoAngle + ((servoAngle < target) ? 1 : -1));
  }
}

void printHelp() {
  Serial.println(F("--- AutoPaint bench test ---"));
  Serial.println(F("x / X  jog X away from / toward its limit switch"));
  Serial.println(F("y / Y  jog Y away from / toward its limit switch"));
  Serial.println(F("       (wrong way? flip X_DIR_INVERT / Y_DIR_INVERT)"));
  Serial.println(F("u / d  servo jump to up / down limit"));
  Serial.println(F("       (hold Z buttons to move gradually; servo= shows angle)"));
  Serial.println(F("e      toggle motor enable"));
  Serial.println(F("p      toggle input printout"));
  Serial.println(F("?      show this help"));
  Serial.print(F("Jog distance (mm): "));
  Serial.println(BENCH_JOG_MM);
}

void handleCommand(char c) {
  switch (c) {
    case 'x': jog(xStepper, X_STEPS_PER_MM, BENCH_JOG_MM);  break;
    case 'X': jog(xStepper, X_STEPS_PER_MM, -BENCH_JOG_MM); break;
    case 'y': jog(yStepper, Y_STEPS_PER_MM, BENCH_JOG_MM);  break;
    case 'Y': jog(yStepper, Y_STEPS_PER_MM, -BENCH_JOG_MM); break;
    case 'u': setServo(SERVO_UP_DEG);   Serial.println(F("Servo up"));   break;
    case 'd': setServo(SERVO_DOWN_DEG); Serial.println(F("Servo down")); break;
    case 'e': setMotorsEnabled(!motorsEnabled); break;
    case 'p': printInputs = !printInputs; break;
    case '?': printHelp(); break;
    default: break;   // ignore newlines and unknown keys
  }
}

void printInputLine() {
  Serial.print(F("joyL="));    Serial.print(pressed(JOY_LEFT_PIN));
  Serial.print(F(" joyR="));   Serial.print(pressed(JOY_RIGHT_PIN));
  Serial.print(F(" joyD="));   Serial.print(pressed(JOY_DOWN_PIN));
  Serial.print(F(" joyU="));   Serial.print(pressed(JOY_UP_PIN));
  Serial.print(F(" xLim="));   Serial.print(pressed(X_LIMIT_PIN));
  Serial.print(F(" yLim="));   Serial.print(pressed(Y_LIMIT_PIN));
  Serial.print(F(" zUp="));    Serial.print(pressed(Z_UP_BUTTON_PIN));
  Serial.print(F(" zDown="));  Serial.print(pressed(Z_DOWN_BUTTON_PIN));
  Serial.print(F(" servo="));  Serial.println(servoAngle);
}

}  // namespace

void setup() {
  Serial.begin(SERIAL_BAUD);

  digitalWrite(STEPPER_EN_PIN, HIGH);   // set HIGH before OUTPUT so drivers never blip on
  pinMode(STEPPER_EN_PIN, OUTPUT);
  pinMode(X_LIMIT_PIN, INPUT_PULLUP);
  pinMode(Y_LIMIT_PIN, INPUT_PULLUP);
  pinMode(JOY_LEFT_PIN, INPUT_PULLUP);
  pinMode(JOY_RIGHT_PIN, INPUT_PULLUP);
  pinMode(JOY_DOWN_PIN, INPUT_PULLUP);
  pinMode(JOY_UP_PIN, INPUT_PULLUP);
  pinMode(Z_UP_BUTTON_PIN, INPUT_PULLUP);
  pinMode(Z_DOWN_BUTTON_PIN, INPUT_PULLUP);

  xStepper.setPinsInverted(X_DIR_INVERT, false, false);
  yStepper.setPinsInverted(Y_DIR_INVERT, false, false);
  xStepper.setMaxSpeed(X_MAX_SPEED_STEPS_S);
  yStepper.setMaxSpeed(Y_MAX_SPEED_STEPS_S);
  xStepper.setAcceleration(X_ACCEL_STEPS_S2);
  yStepper.setAcceleration(Y_ACCEL_STEPS_S2);

  zServo.attach(Z_SERVO_PIN);
  setServo(SERVO_UP_DEG);

  printHelp();
  setMotorsEnabled(false);
}

void loop() {
  while (Serial.available() > 0) {
    handleCommand((char)Serial.read());
  }

  stopAtLimit(xStepper, X_LIMIT_PIN);
  stopAtLimit(yStepper, Y_LIMIT_PIN);
  xStepper.run();
  yStepper.run();

  updateServoButtons();

  // Printing slows the loop, so skip it while a motor is moving.
  bool moving = xStepper.isRunning() || yStepper.isRunning();
  if (printInputs && !moving && millis() - lastPrintMs >= BENCH_PRINT_MS) {
    lastPrintMs = millis();
    printInputLine();
  }
}
