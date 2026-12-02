// AutoPaint configuration: all pins, dimensions, speeds, and tuning values.

#pragma once

#include <Arduino.h>

// ===========================================================================
// Pins
// ===========================================================================

// Stepper drivers (A4988)
constexpr uint8_t X_DIR_PIN        = 2;   // X direction
constexpr uint8_t X_STEP_PIN       = 3;   // X step
constexpr uint8_t Y_DIR_PIN        = 4;   // Y direction
constexpr uint8_t Y_STEP_PIN       = 5;   // Y step
constexpr uint8_t STEPPER_EN_PIN   = 6;   // shared enable for both drivers, active LOW

// Limit switches (to ground, LOW = pressed)
constexpr uint8_t X_LIMIT_PIN      = 10;  // X home switch
constexpr uint8_t Y_LIMIT_PIN      = 11;  // Y home switch

// Arcade joystick (to ground, LOW = pressed)
constexpr uint8_t JOY_LEFT_PIN     = A0;  // X- direction
constexpr uint8_t JOY_RIGHT_PIN    = A1;  // X+ direction
constexpr uint8_t JOY_DOWN_PIN     = A2;  // Y- direction
constexpr uint8_t JOY_UP_PIN       = A3;  // Y+ direction

// Z push buttons (to ground, LOW = pressed)
constexpr uint8_t Z_UP_BUTTON_PIN   = A4; // raise brush
constexpr uint8_t Z_DOWN_BUTTON_PIN = A5; // lower brush

// Z axis servo
constexpr uint8_t Z_SERVO_PIN      = 9;   // servo signal

// ===========================================================================
// Drive mechanics
// ===========================================================================
constexpr uint8_t MICROSTEPS            = 4;      // microsteps per full step (must match driver MS pins)

constexpr uint16_t X_MOTOR_STEPS_PER_REV = 200;   // X motor full steps per revolution
constexpr float    X_LEAD_MM             = 13.6f; // X travel per motor revolution, mm
constexpr uint16_t Y_MOTOR_STEPS_PER_REV = 200;   // Y motor full steps per revolution
constexpr float    Y_LEAD_MM             = 16.8f; // Y travel per motor revolution, mm

// Travel from the home position to the far end
constexpr float X_TRAVEL_MM = 164.0f;   // mm
constexpr float Y_TRAVEL_MM = 314.0f;   // mm

// ===========================================================================
// Motion
// ===========================================================================
constexpr float X_MAX_SPEED_MM_S   = 25.5f;   // X max speed, mm/s
constexpr float Y_MAX_SPEED_MM_S   = 31.5f;   // Y max speed, mm/s
constexpr float X_ACCEL_MM_S2      = 51.0f;   // X acceleration, mm/s^2
constexpr float Y_ACCEL_MM_S2      = 63.0f;   // Y acceleration, mm/s^2
constexpr float HOMING_SPEED_MM_S  = 15.0f;   // homing speed, mm/s
constexpr float X_HOMING_BACKOFF_MM = 2.9f;   // X distance moved off the switch after homing, mm
constexpr float Y_HOMING_BACKOFF_MM = 4.0f;   // Y distance moved off the switch after homing, mm

// Motor direction (homing moves toward the limit switches)
constexpr bool X_DIR_INVERT = true;    // reverse X motor direction
constexpr bool Y_DIR_INVERT = true;    // reverse Y motor direction

// ===========================================================================
// Joystick
// ===========================================================================
constexpr bool JOY_X_INVERT = false;   // reverse joystick X direction
constexpr bool JOY_Y_INVERT = false;   // reverse joystick Y direction

// ===========================================================================
// Z servo
// ===========================================================================
constexpr uint8_t SERVO_UP_DEG      = 0;      // brush fully lifted, degrees
constexpr uint8_t SERVO_DOWN_DEG    = 180;    // brush fully down, degrees
constexpr float   SERVO_SPEED_DEG_S = 30.0f;  // servo speed while a Z button is held, deg/s
constexpr uint16_t SERVO_HOME_WAIT_MS = 1000; // power-up wait for the servo to lift, ms

// ===========================================================================
// Timing and serial
// ===========================================================================
constexpr unsigned long SERIAL_BAUD = 115200;  // serial baud rate (matches platformio.ini)
constexpr uint16_t MOTION_UPDATE_MS = 5;       // time between speed ramp updates, ms
constexpr uint16_t JOY_POLL_MS      = 20;      // time between joystick reads, ms
constexpr uint16_t BUTTON_POLL_MS   = 20;      // time between Z button reads, ms
constexpr float    MS_PER_S         = 1000.0f; // milliseconds per second

// ===========================================================================
// Bench test
// ===========================================================================
constexpr float    BENCH_JOG_MM     = 10.0f;    // distance per jog command, mm
constexpr float    BENCH_JOY_RUN_MM = 1000.0f;  // distance queued while the joystick is held, mm
constexpr uint16_t BENCH_PRINT_MS   = 250;      // time between input printouts, ms

// ===========================================================================
// Derived values (computed from the values above)
// ===========================================================================
constexpr float X_STEPS_PER_MM = (float)X_MOTOR_STEPS_PER_REV * MICROSTEPS / X_LEAD_MM;  // steps/mm
constexpr float Y_STEPS_PER_MM = (float)Y_MOTOR_STEPS_PER_REV * MICROSTEPS / Y_LEAD_MM;  // steps/mm

constexpr long X_TRAVEL_STEPS = (long)(X_TRAVEL_MM * X_STEPS_PER_MM);   // steps
constexpr long Y_TRAVEL_STEPS = (long)(Y_TRAVEL_MM * Y_STEPS_PER_MM);   // steps

constexpr float X_MAX_SPEED_STEPS_S = X_MAX_SPEED_MM_S * X_STEPS_PER_MM;   // steps/s
constexpr float Y_MAX_SPEED_STEPS_S = Y_MAX_SPEED_MM_S * Y_STEPS_PER_MM;   // steps/s
constexpr float X_ACCEL_STEPS_S2    = X_ACCEL_MM_S2 * X_STEPS_PER_MM;      // steps/s^2
constexpr float Y_ACCEL_STEPS_S2    = Y_ACCEL_MM_S2 * Y_STEPS_PER_MM;      // steps/s^2
constexpr float X_HOMING_STEPS_S    = HOMING_SPEED_MM_S * X_STEPS_PER_MM;  // steps/s
constexpr float Y_HOMING_STEPS_S    = HOMING_SPEED_MM_S * Y_STEPS_PER_MM;  // steps/s

constexpr uint16_t SERVO_STEP_MS = (uint16_t)(MS_PER_S / SERVO_SPEED_DEG_S);  // ms per 1 degree servo step

constexpr long X_HOMING_BACKOFF_STEPS = (long)(X_HOMING_BACKOFF_MM * X_STEPS_PER_MM);  // steps
constexpr long Y_HOMING_BACKOFF_STEPS = (long)(Y_HOMING_BACKOFF_MM * Y_STEPS_PER_MM);  // steps
constexpr long X_BENCH_JOY_RUN_STEPS  = (long)(BENCH_JOY_RUN_MM * X_STEPS_PER_MM);     // steps
constexpr long Y_BENCH_JOY_RUN_STEPS  = (long)(BENCH_JOY_RUN_MM * Y_STEPS_PER_MM);     // steps

// ===========================================================================
// Compile-time checks
// ===========================================================================
constexpr float MAX_STEP_RATE_STEPS_S = 4000.0f;  // max total X+Y step rate the Uno can generate, steps/s
static_assert(X_MAX_SPEED_STEPS_S + Y_MAX_SPEED_STEPS_S <= MAX_STEP_RATE_STEPS_S,
              "Combined X+Y max speed exceeds Uno step rate");
static_assert(SERVO_UP_DEG <= 180 && SERVO_DOWN_DEG <= 180, "Servo angles must be 0-180 deg");
static_assert(SERVO_SPEED_DEG_S >= 1.0f && SERVO_SPEED_DEG_S <= MS_PER_S, "Servo speed must be 1-1000 deg/s");
