# AutoPaint

A joystick-controlled painting gantry built for ECEN 1400. An arcade joystick moves the brush in
X and Y on two stepper-driven axes, and two push buttons raise and lower the brush with a servo (Z).

![AutoPaint schematic](hardware/AutoPaint_Schematic.svg)

Full schematic: [hardware/AutoPaint_Schematic.pdf](hardware/AutoPaint_Schematic.pdf)
(KiCad 10 project files are in [hardware/](hardware/)).

## Hardware

| Part | Details |
|------|---------|
| Controller | Arduino Uno R3 |
| X / Y motors | Bipolar steppers (200 steps/rev), A4988 drivers at 1/4 microstepping |
| Y axis | Dual lead screws synced by a belt, driven by one motor |
| Z axis | Hobby servo on its own 5 V supply (LM2596 buck converter) |
| Inputs | 4-way arcade joystick, Z-Up / Z-Down buttons, one limit switch per axis |
| Power | 12 V barrel jack with on/off switch |

### Pin map

| Function | Pin |
|----------|-----|
| X DIR / STEP | D2 / D3 |
| Y DIR / STEP | D4 / D5 |
| Driver enable (both, active LOW) | D6 |
| Z servo | D9 |
| X / Y limit switch | D10 / D11 |
| Joystick left / right / down / up | A0 / A1 / A2 / A3 |
| Z-Up / Z-Down button | A4 / A5 |

All switches and buttons connect to GND and use the Uno's internal pull-ups (LOW = pressed).
Every pin and tuning value is defined in [include/config.h](include/config.h).

## How it works

1. **Power-up:** the servo lifts the brush.
2. **Homing:** both axes move toward their limit switches, back off slightly, and set that point
   as position 0.
3. **Drive:** the joystick runs each axis at full speed with smooth acceleration; diagonals move
   both axes. Soft limits stop the carriage before the end of travel (X 164 mm, Y 314 mm).
4. **Brush height:** holding Z-Up or Z-Down moves the servo gradually; releasing stops it.

## Code layout

| File | Purpose |
|------|---------|
| [src/main.cpp](src/main.cpp) | Startup sequence and main loop |
| [src/motion.cpp](src/motion.cpp) | Stepper homing, acceleration, and soft limits |
| [src/joystick.cpp](src/joystick.cpp) | Joystick reading |
| [src/limit_switches.cpp](src/limit_switches.cpp) | Limit switch reading |
| [src/servo_z.cpp](src/servo_z.cpp) | Servo and Z buttons |
| [src/bench/bench_main.cpp](src/bench/bench_main.cpp) | Standalone hardware test over serial |
| [include/config.h](include/config.h) | All pins, dimensions, speeds, and tuning values |

## Building and uploading

Requires [PlatformIO](https://platformio.org/) (VS Code extension or CLI). Libraries
(AccelStepper, Servo) install automatically.

```
pio run -e firmware -t upload    # main firmware
pio run -e bench -t upload       # hardware bench test
pio device monitor               # serial monitor, 115200 baud
```
