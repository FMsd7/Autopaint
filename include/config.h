// AutoPaint configuration: every pin, dimension, speed, and tuning value.
// No raw numbers belong anywhere else in the code.
//
// ---------------------------------------------------------------------------
// TBD LIST - values still to be measured / decided
// ---------------------------------------------------------------------------
//  X axis:   motor steps/rev, drive (lead screw vs belt) and pitch, travel length
//  Y axis:   motor steps/rev, lead screw lead, travel length
//  Motion:   max speed, acceleration, homing speed, homing backoff
//  Direction: X/Y motor direction inversion (check with bench test)
//  Joystick: which switch is which direction / axis inversion (check with bench test)
//  Z servo:  up/down limit angles and move speed (mechanism still in development)
// ---------------------------------------------------------------------------

#pragma once

#include <Arduino.h>

// ===========================================================================
// Pins
// ===========================================================================
// From schematic "AutoPaint v1" (2026-09-18, STEP/DIR swapped 2026-10-07, arcade joystick
// on A0-A3 and Z buttons moved to A4/A5 2026-10-20). Net names in brackets.

// Stepper drivers (A4988)
constexpr uint8_t X_DIR_PIN        = 2;   // digital pin [X-DIR]
constexpr uint8_t X_STEP_PIN       = 3;   // digital pin [X-STEP]
constexpr uint8_t Y_DIR_PIN        = 4;   // digital pin [Y-DIR]
constexpr uint8_t Y_STEP_PIN       = 5;   // digital pin [Y-STEP]
constexpr uint8_t STEPPER_EN_PIN   = 6;   // digital pin [EN], shared by both drivers, active LOW;
                                          // R2 10k pulls it high so drivers stay off until driven LOW

// Limit switches (to ground, INPUT_PULLUP, LOW = pressed)
constexpr uint8_t X_LIMIT_PIN      = 10;  // digital pin [X-LIM]
constexpr uint8_t Y_LIMIT_PIN      = 11;  // digital pin [Y-LIM]

// Arcade joystick: 4 direction microswitches, common wire to ground (INPUT_PULLUP, LOW = pressed)
constexpr uint8_t JOY_LEFT_PIN     = A0;  // used as digital pin [JOY-L], X- direction
constexpr uint8_t JOY_RIGHT_PIN    = A1;  // used as digital pin [JOY-R], X+ direction
constexpr uint8_t JOY_DOWN_PIN     = A2;  // used as digital pin [JOY-D], Y- direction
constexpr uint8_t JOY_UP_PIN       = A3;  // used as digital pin [JOY-U], Y+ direction

// Z up/down push buttons (to ground, INPUT_PULLUP, LOW = pressed)
constexpr uint8_t Z_UP_BUTTON_PIN   = A4; // used as digital pin [Z-UP]
constexpr uint8_t Z_DOWN_BUTTON_PIN = A5; // used as digital pin [Z-DOWN]

// Z axis servo (powered from LM2596 +5V-SERVO rail)
constexpr uint8_t Z_SERVO_PIN      = 9;   // digital pin [SERVO]

// ===========================================================================
// Drive mechanics
// ===========================================================================
constexpr uint8_t MICROSTEPS            = 8;      // microsteps/full step (A4988 1/8: MS1=MS2=HIGH, MS3=LOW)

constexpr uint16_t X_MOTOR_STEPS_PER_REV = 200;   // full steps/rev - TBD - placeholder
constexpr float    X_LEAD_MM             = 8.0f;  // mm of travel per motor rev - TBD - placeholder
constexpr uint16_t Y_MOTOR_STEPS_PER_REV = 200;   // full steps/rev - TBD - placeholder
constexpr float    Y_LEAD_MM             = 8.0f;  // mm of travel per motor rev - TBD - placeholder

// Travel (distance from home switch to far end)
constexpr float X_TRAVEL_MM = 300.0f;   // mm - TBD - placeholder
constexpr float Y_TRAVEL_MM = 300.0f;   // mm - TBD - placeholder

// ===========================================================================
// Motion
// ===========================================================================
constexpr float X_MAX_SPEED_MM_S   = 10.0f;   // mm/s - TBD - placeholder (X+Y step rate must fit MAX_STEP_RATE_STEPS_S)
constexpr float Y_MAX_SPEED_MM_S   = 10.0f;   // mm/s - TBD - placeholder (X+Y step rate must fit MAX_STEP_RATE_STEPS_S)
constexpr float X_ACCEL_MM_S2      = 40.0f;   // mm/s^2 - TBD - placeholder
constexpr float Y_ACCEL_MM_S2      = 40.0f;   // mm/s^2 - TBD - placeholder
constexpr float HOMING_SPEED_MM_S  = 3.0f;    // mm/s - TBD - placeholder
constexpr float HOMING_BACKOFF_MM  = 2.0f;    // mm moved off the switch after it triggers - TBD - placeholder
constexpr float HOMING_EXTRA_MM    = 20.0f;   // mm past full travel before homing gives up - TBD - placeholder

// Homing moves toward the limit switches (negative direction). If an axis moves
// away from its switch, flip its invert flag.
constexpr bool X_DIR_INVERT = false;   // true/false - TBD - placeholder
constexpr bool Y_DIR_INVERT = false;   // true/false - TBD - placeholder

// ===========================================================================
// Joystick
// ===========================================================================
// On/off switches: an axis runs at full speed (with acceleration ramping) or stops.
constexpr bool JOY_X_INVERT = false; // true/false, flip if stick X moves the wrong way - TBD - placeholder
constexpr bool JOY_Y_INVERT = false; // true/false, flip if stick Y moves the wrong way - TBD - placeholder

// ===========================================================================
// Z servo
// ===========================================================================
// Holding Z-UP / Z-DOWN moves the servo gradually; it stops when released or at a limit.
constexpr uint8_t SERVO_UP_DEG      = 150;    // degrees, upper limit (brush fully lifted) - TBD - placeholder
constexpr uint8_t SERVO_DOWN_DEG    = 30;     // degrees, lower limit (brush fully down) - TBD - placeholder
constexpr float   SERVO_SPEED_DEG_S = 30.0f;  // deg/s while a Z button is held - TBD - placeholder

// ===========================================================================
// Timing and serial
// ===========================================================================
constexpr unsigned long SERIAL_BAUD = 115200;  // baud, must match monitor_speed in platformio.ini
constexpr uint16_t MOTION_UPDATE_MS = 5;       // ms between speed ramp updates
constexpr uint16_t JOY_POLL_MS      = 20;      // ms between joystick reads
constexpr uint16_t BUTTON_POLL_MS   = 20;      // ms between Z button reads (also debounces)
constexpr float    MS_PER_S         = 1000.0f; // unit conversion

// ===========================================================================
// Bench test (env:bench only)
// ===========================================================================
constexpr float    BENCH_JOG_MM   = 10.0f;  // mm moved per jog command
constexpr uint16_t BENCH_PRINT_MS = 250;    // ms between input printouts

// ===========================================================================
// Derived values - computed, do not edit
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

constexpr uint16_t SERVO_STEP_MS = (uint16_t)(MS_PER_S / SERVO_SPEED_DEG_S);  // ms per 1 deg servo step

constexpr long X_HOMING_BACKOFF_STEPS = (long)(HOMING_BACKOFF_MM * X_STEPS_PER_MM);               // steps
constexpr long Y_HOMING_BACKOFF_STEPS = (long)(HOMING_BACKOFF_MM * Y_STEPS_PER_MM);               // steps
constexpr long X_HOMING_MAX_STEPS = (long)((X_TRAVEL_MM + HOMING_EXTRA_MM) * X_STEPS_PER_MM);     // steps
constexpr long Y_HOMING_MAX_STEPS = (long)((Y_TRAVEL_MM + HOMING_EXTRA_MM) * Y_STEPS_PER_MM);     // steps

// The Uno can only generate about 4000 steps/s in software, shared by all axes
// stepped from the same loop (both axes can run at full speed at once).
constexpr float MAX_STEP_RATE_STEPS_S = 4000.0f;  // steps/s, total software stepping limit
static_assert(X_MAX_SPEED_STEPS_S + Y_MAX_SPEED_STEPS_S <= MAX_STEP_RATE_STEPS_S,
              "Combined X+Y max speed exceeds Uno step rate");
static_assert(SERVO_UP_DEG <= 180 && SERVO_DOWN_DEG <= 180, "Servo angles must be 0-180 deg");
static_assert(SERVO_SPEED_DEG_S >= 1.0f && SERVO_SPEED_DEG_S <= MS_PER_S, "Servo speed must be 1-1000 deg/s");