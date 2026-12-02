# AutoPaint

Joystick-controlled painting gantry (ECEN1400 project).

## Hardware
- Board: Arduino Uno R3 (ATmega328P, 2 KB RAM, 32 KB flash)
- Stepper drivers: A4988 x2, 1/4 microstepping (MS1 to +5V; MS2, MS3 to GND), RESET and SLEEP tied
  to +5V, 100 uF cap on each VMOT.
  Coarser stepping because the Uno's ~4000 steps/s total (X+Y) software step limit caps speed
  (1/16 -> 1/8 -> 1/4, 2026-10-28). MICROSTEPS in config.h must match the MS wiring.
- X axis: [motor type, steps/rev, lead screw or belt pitch]
- Y axis: dual lead screws synced by belt, driven by one motor (schematic v1)
- Z axis: servo (mechanism still in development)
- Limit switches: one per axis at the home (min) end, INPUT_PULLUP (LOW = pressed). Microswitch
  wiring: COM to GND, NO to the Uno pin, NC unused (code assumes NO; NC would need inverted reads).
- Input: arcade joystick, 5 wires (4 direction microswitches + common to GND), on/off only, no 5 V
  needed. Plus Z-UP / Z-DOWN push buttons.
- Power: 12 V barrel jack -> SW3 on/off -> +12V (motor VMOT and Uno VIN).
  Uno 5 V feeds driver logic. Servo has its own LM2596 5 V rail (GND common with Uno).
  Buck module is an HW-411 (adjustable LM2596 board): set output to 5.0 V with its pot before
  connecting the servo; no extra parts needed. 470-1000 uF cap across the servo +/- is recommended.

## Pin map (source of truth is include/config.h)
- X DIR D2, X STEP D3, Y DIR D4, Y STEP D5, shared driver EN D6 (active LOW, R2 10k pull-up)
  (DIR before STEP to match the physical wiring order)
- Z servo D9; X limit D10, Y limit D11
- Joystick: LEFT A0, RIGHT A1, DOWN A2, UP A3 (one 4-pin connector + common GND)
- Z-UP button A4, Z-DOWN button A5
- All switches/buttons: to GND, INPUT_PULLUP, LOW = pressed. A4/A5 are I2C pins: unusable for I2C now.
- Free pins: D7, D8, D12 (D13 has the LED; avoid for inputs). D0/D1 are USB serial.
- Final schematic: hardware/CDR Schematic for visual.kicad_sch (KiCad 10), with exported
  hardware/AutoPaint_Schematic.pdf and .svg. Shows 1/4 microstepping, 5-pin joystick on A0-A3,
  Z buttons on A4/A5. Copied from Documents/AutoPaintSchematic v1/CDR Schematic for visual on
  2026-12-02: if the schematic is edited there, re-copy it and re-export (kicad-cli sch export pdf/svg).
  The older "AutoPaintSchematic v1" project is out of date.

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
- Power-up: servo to SERVO_UP_DEG, wait SERVO_HOME_WAIT_MS (no servo feedback; Z buttons ignored),
  then both axes home toward their limit switches, back off, set position 0.
- Homing has no distance limit or failure state (removed 2026-11-08 at the user's request): it
  seeks until the switch triggers, so a dead switch or wrong DIR_INVERT grinds into the frame.
- After homing: each joystick direction runs its axis at full max speed (on/off, no proportional
  speed) with acceleration ramping; diagonals move both axes; soft limits keep 0..travel.
- Z buttons work any time after the servo wait: holding one moves the servo gradually (SERVO_SPEED_DEG_S) toward
  SERVO_UP_DEG / SERVO_DOWN_DEG, which are the travel limits; releasing stops it (variable height).
- Bench test: prints joyL/R/D/U, limit switches, Z buttons (1 = pressed) and servo angle; keys x/X y/Y jog,
  u/d servo jump to up/down limit, e enable, p print, ? help. Z buttons behave as in firmware.
  Joystick drives X/Y at max speed (no far-end soft limit). Hitting a limit switch zeroes that axis
  at -X/Y_HOMING_BACKOFF_MM, so the printed xPos/yPos (mm) equal firmware coordinates: the far-end
  reading is X/Y_TRAVEL_MM directly. Valid for the current X/Y_LEAD_MM; if the lead changes,
  rescale travel (travel x new lead / old lead) or re-measure.

## Status
- Servo + Z buttons bench-tested (2026-10-12): hold-to-move works. With 30..90 deg commanded the
  servo only moved ~40 deg, so the range was widened to 30..150. Servo went DOWN at power-up, so
  (2026-11-04) UP = 30, DOWN = 150 (smaller angle lifts; verified: servo now goes up at power-up).
  2026-11-08: full range UP = 0, DOWN = 180 (untested; buzzing at an end = hard stop, pull it in). It stopped working after
  a few seconds: likely the servo browning out the Uno on USB/Uno 5 V (no code timeout exists).
  Check for the bench header reprinting (= reset); fix by using the separate servo 5 V rail
  (common GND) or a 100-470 uF cap at the servo.
  Z buttons were on A2/A3 for that test; now A4/A5 (rewire).
- A4988 current limit: Vref = I_limit x 8 x Rsense (sense resistor R050/R068/R100). Vref set on
  both drivers (2026-11-08; value not recorded). Vref does not depend on microstepping.
- Leads measured 2026-11-08 from one 10 mm jog: X 13.6 mm (moved 17), Y 16.8 mm (moved 21); were 8.
  Re-check over 10 jogs for accuracy. All mm values are real mm from here on.
- Max speed: smooth on hardware at 1500 steps/s per axis, accel 3000 steps/s^2 (2026-11-04; rough
  at 2000 steps/s / 4000 steps/s^2). With the measured leads that is X 25.5 / Y 31.5 mm/s,
  accel X 51 / Y 63 mm/s^2. Team wants max speed: if raising, change one value at a time.
- Both motors working on hardware (2026-10-28). The erratic motor (rough, reversing at random points)
  was bad crimping on its motor wires: if it recurs, check crimps and coil pairing first.
  Commands must be typed in the serial monitor (pio device monitor), not the PowerShell terminal.
  Never (un)plug motors with 12 V on: it can destroy the A4988.
- Homing (X/Y_DIR_INVERT = true) and joystick directions: all working on hardware (2026-11-08).
  Homing speed 15 mm/s (real), untested.
- Travel (2026-11-08): old code-mm limits 195/290 went much too far (wrong 8 mm leads). 150/250 real
  mm tested, then X 164 mm, Y 314 mm (untested). Physical length ~235/330 mm.
  Microstepping is 1/4 (MICROSTEPS = 4).
  Homing backoff: X 2.9 mm, Y 4 mm (untested). Soft limits are distance-based: the ramp caps speed
  at sqrt(2 x accel x distance left), so they hold for any max speed/accel (stop dist = v^2/2a).
- 2026-12-02: code declared final by the user and pushed to GitHub (origin FMsd7/Autopaint).
- Gotcha: the project is in OneDrive and syncs from two PCs. Sync conflicts create "<name>-Baloo.*"
  copies and can put an OLD version back under the real name; a second .cpp in src/ breaks the build.
  Compare dates/contents before using either, keep the newest, then delete the stale copy.

## Keeping this file current
Update this context.md yourself, without being asked, in the same session whenever something important
is discovered or added, and tell the user what changed. Examples:
- A config.h value is changed or re-measured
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

## Values (final as of 2026-12-02)
The user declared all code and config.h values final: no TBD list or "TBD"/"untested" notes.
- Every pin, dimension, speed, and tuning value is a named constant in include/config.h.
- No raw numbers anywhere else in the code.
- Use physical units (mm, mm/s, mm/s^2) and derive step values from them,
  e.g. STEPS_PER_MM computed from steps/rev, microsteps, and screw lead.

## Comment style
Comments are short, basic descriptions of each section/function/constant (what it is or does,
plus units). No history, dates, test notes, or uncertainty in code comments; those belong here.
