// Hardware bench test: checks wiring and moves each part from serial commands.
// Uses only config.h, not the firmware modules.
//
//   Upload:  pio run -e bench -t upload
//   Monitor: pio device monitor -e bench

#include <Arduino.h>
#include <AccelStepper.h>
#include <Servo.h>
#include "config.h"

namespace {

AccelStepper xStepper(AccelStepper::DRIVER, X_STEP_PIN, X_DIR_PIN);
AccelStepper yStepper(AccelStepper::DRIVER, Y_STEP_PIN, Y_DIR_PIN);
Servo zServo;

// State
bool motorsEnabled = false;
bool printInputs = true;
unsigned long lastPrintMs = 0;
uint8_t servoAngle = SERVO_UP_DEG;
unsigned long lastServoStepMs = 0;

// Position tracking (valid after each axis hits its limit switch)
bool xZeroed = false;
bool yZeroed = false;
int8_t lastJoyX = 0;
int8_t lastJoyY = 0;
unsigned long lastJoyMs = 0;

// True while a switch is pressed (LOW)
bool pressed(uint8_t pin) {
  return digitalRead(pin) == LOW;
}

// Combine two opposite switches into -1, 0, or +1
int8_t joyDirection(uint8_t negativePin, uint8_t positivePin, bool invert) {
  int8_t dir = (int8_t)pressed(positivePin) - (int8_t)pressed(negativePin);
  return invert ? -dir : dir;
}

// Turn both drivers on or off (enable pin is active LOW)
void setMotorsEnabled(bool on) {
  motorsEnabled = on;
  digitalWrite(STEPPER_EN_PIN, on ? LOW : HIGH);
  Serial.println(on ? F("Motors ENABLED") : F("Motors disabled"));
}

// Move an axis a set distance
void jog(AccelStepper &stepper, float stepsPerMm, float mm) {
  if (!motorsEnabled) {
    Serial.println(F("Motors are disabled - press e first"));
    return;
  }
  stepper.move((long)(mm * stepsPerMm));
}

// Stop an axis at its limit switch and set its position (matches firmware coordinates)
void stopAtLimit(AccelStepper &stepper, uint8_t limitPin, long backoffSteps, bool &zeroed) {
  if (stepper.distanceToGo() < 0 && pressed(limitPin)) {
    stepper.setCurrentPosition(-backoffSteps);
    zeroed = true;
    Serial.println(F("Limit switch hit - jog stopped, position zeroed"));
  }
}

// Run an axis while the joystick is held, stop when released
void driveFromJoystick(AccelStepper &stepper, int8_t dir, int8_t &lastDir, long runSteps) {
  if (dir == lastDir) {
    return;
  }
  lastDir = dir;
  if (!motorsEnabled) {
    return;
  }
  if (dir == 0) {
    stepper.stop();
  } else {
    stepper.move(dir * runSteps);
  }
}

// Read the joystick and drive both axes
void updateJoystick() {
  if (millis() - lastJoyMs < JOY_POLL_MS) {
    return;
  }
  lastJoyMs = millis();
  driveFromJoystick(xStepper, joyDirection(JOY_LEFT_PIN, JOY_RIGHT_PIN, JOY_X_INVERT),
                    lastJoyX, X_BENCH_JOY_RUN_STEPS);
  driveFromJoystick(yStepper, joyDirection(JOY_DOWN_PIN, JOY_UP_PIN, JOY_Y_INVERT),
                    lastJoyY, Y_BENCH_JOY_RUN_STEPS);
}

// Print an axis position in mm (? until the axis is zeroed)
void printPosition(const __FlashStringHelper *label, AccelStepper &stepper, float stepsPerMm,
                   bool zeroed) {
  Serial.print(label);
  if (zeroed) {
    Serial.print(stepper.currentPosition() / stepsPerMm, 1);
  } else {
    Serial.print(F("?"));
  }
}

// Move the servo to an angle
void setServo(uint8_t deg) {
  servoAngle = deg;
  zServo.write(servoAngle);
}

// While one Z button is held, move the servo 1 degree toward that button's limit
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

// Print the command list
void printHelp() {
  Serial.println(F("--- AutoPaint bench test ---"));
  Serial.println(F("x / X  jog X away from / toward its limit switch"));
  Serial.println(F("y / Y  jog Y away from / toward its limit switch"));
  Serial.println(F("u / d  servo jump to up / down limit"));
  Serial.println(F("       (hold Z buttons to move gradually; servo= shows angle)"));
  Serial.println(F("joystick  drive X/Y at max speed (no far-end limit: release in time!)"));
  Serial.println(F("Position: drive each axis into its switch (pos zeroes); xPos/yPos in mm"));
  Serial.println(F("e      toggle motor enable"));
  Serial.println(F("p      toggle input printout"));
  Serial.println(F("?      show this help"));
  Serial.print(F("Jog distance (mm): "));
  Serial.println(BENCH_JOG_MM);
}

// Run one serial command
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
    default: break;
  }
}

// Print all inputs and positions on one line
void printInputLine() {
  Serial.print(F("joyL="));    Serial.print(pressed(JOY_LEFT_PIN));
  Serial.print(F(" joyR="));   Serial.print(pressed(JOY_RIGHT_PIN));
  Serial.print(F(" joyD="));   Serial.print(pressed(JOY_DOWN_PIN));
  Serial.print(F(" joyU="));   Serial.print(pressed(JOY_UP_PIN));
  Serial.print(F(" xLim="));   Serial.print(pressed(X_LIMIT_PIN));
  Serial.print(F(" yLim="));   Serial.print(pressed(Y_LIMIT_PIN));
  Serial.print(F(" zUp="));    Serial.print(pressed(Z_UP_BUTTON_PIN));
  Serial.print(F(" zDown="));  Serial.print(pressed(Z_DOWN_BUTTON_PIN));
  Serial.print(F(" servo="));  Serial.print(servoAngle);
  printPosition(F(" xPos="), xStepper, X_STEPS_PER_MM, xZeroed);
  printPosition(F(" yPos="), yStepper, Y_STEPS_PER_MM, yZeroed);
  Serial.println();
}

}  // namespace

// Set up pins, motors, and servo (motors start disabled)
void setup() {
  Serial.begin(SERIAL_BAUD);

  digitalWrite(STEPPER_EN_PIN, HIGH);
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

// Main loop: commands, motion, servo, printout
void loop() {
  while (Serial.available() > 0) {
    handleCommand((char)Serial.read());
  }

  updateJoystick();
  stopAtLimit(xStepper, X_LIMIT_PIN, X_HOMING_BACKOFF_STEPS, xZeroed);
  stopAtLimit(yStepper, Y_LIMIT_PIN, Y_HOMING_BACKOFF_STEPS, yZeroed);
  xStepper.run();
  yStepper.run();

  updateServoButtons();

  // Print inputs only while the motors are stopped
  bool moving = xStepper.isRunning() || yStepper.isRunning();
  if (printInputs && !moving && millis() - lastPrintMs >= BENCH_PRINT_MS) {
    lastPrintMs = millis();
    printInputLine();
  }
}
