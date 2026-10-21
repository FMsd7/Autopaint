# AutoPaint

Joystick-controlled painting gantry (ECEN1400 project).

## Hardware
- Board: Arduino Uno R3 (ATmega328P, 2 KB RAM, 32 KB flash)
- Stepper drivers: A4988 x2, 1/8 microstepping (MS1, MS2 to +5V; MS3 to GND), RESET and SLEEP tied
  to +5V, 100 uF cap on each VMOT. Schematic v1 still shows MS3 on +5V (1/16): update it.
  Changed from 1/16 to 1/8 because the Uno's ~4000 steps/s total (X+Y) software step limit caps speed.
- X axis: [motor type, steps/rev, lead screw or belt pitch]
- Y axis: dual lead screws synced by belt, driven by one motor (schematic v1)
- Z axis: servo (mechanism still in development)
- Limit switches: one per axis at the home (min) end, wired to ground, INPUT_PULLUP (LOW = pressed)
- Input: arcade joystick, 5 wires (4 direction microswitches + common to GND), on/off only, no 5 V
  needed. Plus Z-UP / Z-DOWN push buttons.
- Power: 12 V barrel jack -> SW3 on/off -> +12V (motor VMOT and Uno VIN).
  Uno 5 V feeds driver logic. Servo has its own LM2596 5 V rail (GND common with Uno).

## Pin map (source of truth is include/config.h)
- X DIR D2, X STEP D3, Y DIR D4, Y STEP D5, shared driver EN D6 (active LOW, R2 10k pull-up)
  (DIR before STEP to match the physical wiring order)
- Z servo D9; X limit D10, Y limit D11
- Joystick: LEFT A0, RIGHT A1, DOWN A2, UP A3 (one 4-pin connector + common GND)
- Z-UP button A4, Z-DOWN button A5
- All switches/buttons: to GND, INPUT_PULLUP, LOW = pressed. A4/A5 are I2C pins: unusable for I2C now.
- Free pins: D7, D8, D12 (D13 has the LED; avoid for inputs). D0/D1 are USB serial.
- Schematic v1 is out of date (2026-10-20): J1 must become a 5-pin joystick connector on A0-A3 + GND
  (drop its 5 V and R1 100 ohm), Z buttons move from A2/A3 to A4/A5. Also fix SW1/SW2: switch labelled
  "UP" (SW2) is on net Z-DOWN, "DOWN" (SW1) on Z-UP. Code follows net names.

## Build
- Windows. PlatformIO command: %USERPROFILE%\.platformio\penv\Scripts\pio.exe
- Two environments in platformio.ini (both use include/config.h):
  - firmware (default): src/ minus src/bench/. Upload: pio run -e firmware -t upload
  - bench: standalone hardware test in src/bench/ only. Upload: pio run -e bench -t upload
- Build both: pio run -e firmware -e bench
- Always build both after changes and fix errors before finishing.
- Libraries (lib_deps): AccelStepper, Servo. Serial monitor: pio device monitor
- monitor_speed in platformio.ini must match SERIAL_BAUD in config.h (115200).
- Git repo (branch main), to be shared with teammates via GitHub. .gitignore excludes .pio/ and
  machine-specific .vscode files; .vscode/settings.json and extensions.json are shared on purpose.

## Firmware behavior
- Power-up: servo up, both axes home toward their limit switches, back off, set position 0.
- Homing fails (no switch within travel + HOMING_EXTRA_MM): drivers disabled, error on serial.
- After homing: each joystick direction runs its axis at full max speed (on/off, no proportional
  speed) with acceleration ramping; diagonals move both axes; soft limits keep 0..travel.
- Z buttons work at any time: holding one moves the servo gradually (SERVO_SPEED_DEG_S) toward
  SERVO_UP_DEG / SERVO_DOWN_DEG, which are the travel limits; releasing stops it (variable height).
- Bench test: prints joyL/R/D/U, limit switches, Z buttons (1 = pressed) and servo angle; keys x/X y/Y jog,
  u/d servo jump to up/down limit, e enable, p print, ? help. Z buttons behave as in firmware.

## Status
- Servo + Z buttons bench-tested (2026-10-12): hold-to-move works. With 30..90 deg commanded the
  servo only moved ~40 deg, so SERVO_UP_DEG was raised to 150 (unverified). It stopped working after
  a few seconds: likely the servo browning out the Uno on USB/Uno 5 V (no code timeout exists).
  Check for the bench header reprinting (= reset); fix by using the separate servo 5 V rail
  (common GND) or a 100-470 uF cap at the servo.
  Z buttons were on A2/A3 for that test; now A4/A5 (rewire).
- Steppers, arcade joystick, limit switches not run on hardware yet. Next: bench test to check joystick
  directions (an arcade stick presses the switch opposite the push direction, so swap the pin
  constants or wires if L/R or U/D read backwards), DIR_INVERT, servo angles, screw lead, travel.
- Gotcha: the project is in OneDrive and syncs from two PCs. Sync conflicts create "<name>-Baloo.*"
  copies and can put an OLD version back under the real name; a second .cpp in src/ breaks the build.
  Compare dates/contents before using either, keep the newest, then delete the stale copy.

## Keeping this file current
Update this CLAUDE.md yourself, without being asked, in the same session whenever something important
is discovered or added, and tell the user what changed. Examples:
- A TBD value is measured (also update config.h and its TBD list)
- Hardware, wiring, pins, or the schematic change
- A module, build environment, library, or bench command is added or removed
- Something is tested on hardware (update Status), or a bug/gotcha is found that a future session must know
- The user states a new rule or preference for this project
Keep it short: facts and rules only, no history. Don't copy what the code already says in detail.

## Code rules
- Arduino C++, all pins and constants in include/config.h
- One module per subsystem in src/ (headers in include/): motion, joystick, limit_switches, servo_z
  (not "limits": include/limits.h would shadow the standard <limits.h>; avoid other std header names too)
- Bench code in src/bench/ uses only config.h, not the firmware modules
- No delay() in the main loop; use non-blocking timing
- Keep RAM use low: no String class, use F() for serial text
- Bluetooth/app control is a reach goal; don't add it yet

## Unknown values (TBD)
Pins, dimensions, speeds, and travel limits are not final.
- Every pin, dimension, speed, and tuning value is a named constant in include/config.h.
- No raw numbers anywhere else in the code.
- Each placeholder gets a comment: units, and "TBD - placeholder".
- Use physical units (mm, mm/s, mm/s^2) and derive step values from them,
  e.g. STEPS_PER_MM computed from steps/rev, microsteps, and screw lead.
- Placeholder pins must be valid, non-conflicting Uno pins so the code compiles and can be bench-tested.
- Keep a TBD list at the top of config.h of every value still to be measured.
