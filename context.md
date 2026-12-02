# AutoPaint

Joystick-controlled painting gantry (ECEN1400 project).

## Hardware
- Board: Arduino Uno R3 (ATmega328P, 2 KB RAM, 32 KB flash)
- Stepper drivers: A4988 x2, 1/4 microstepping (MS1 to +5V; MS2, MS3 to GND), RESET and SLEEP tied
  to +5V, 100 uF cap on each VMOT.
  Coarser stepping because the Uno's ~4000 steps/s total (X+Y) software step limit caps speed
  (1/16 -> 1/8 -> 1/4, 2026-10-28). MICROSTEPS in config.h must match the MS wiring.
- X axis: one stepper (200 steps/rev), 13.6 mm travel per rev
- Y axis: dual lead screws synced by belt, driven by one stepper (200 steps/rev), 16.8 mm per rev
- Z axis: servo lifts/lowers the brush
- Limit switches: one per axis at the home (min) end, INPUT_PULLUP (LOW = pressed). Microswitch
  wiring: COM to GND, NO to the Uno pin, NC unused (code assumes NO; NC would need inverted reads).
- Input: arcade joystick, 5 wires (4 direction microswitches + common to GND), on/off only, no 5 V
  needed. Plus Z-UP / Z-DOWN push buttons.
- Power: 12 V barrel jack -> SW1 on/off -> +12V (motor VMOT and Uno VIN).
  Uno 5 V feeds driver logic. Servo has its own LM2596 5 V rail (GND common with Uno).
  Buck module is an HW-411 (adjustable LM2596 board): set output to 5.0 V with its pot before
  connecting the servo; no extra parts needed. 470-1000 uF cap across the servo +/- is recommended.

## Pin map (source of truth is include/config.h)
- X DIR D2, X STEP D3, Y DIR D4, Y STEP D5, shared driver EN D6 (active LOW, R1 10k pull-up)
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

## Status (final, 2026-12-02)
- Code and values are final and on GitHub (origin FMsd7/Autopaint, branch main).
- Final values: 1/4 microstepping; max speed X 25.5 / Y 31.5 mm/s (1500 steps/s per axis; rougher
  at 2000); accel X 51 / Y 63 mm/s^2; travel X 164 / Y 314 mm (frame ~235/330 mm); homing 15 mm/s,
  backoff X 2.9 / Y 4 mm; servo UP 0 deg, DOWN 180 deg (smaller angle lifts the brush).
- Soft limits are distance-based: the ramp caps speed at sqrt(2 x accel x distance left), so they
  hold for any max speed/accel.

## Hardware gotchas
- Servo cutting out after a few seconds = servo browning out the Uno: power it from the LM2596
  rail (common GND) or add a 100-470 uF cap at the servo. A servo buzzing at an end is pushing a
  hard stop: pull that angle limit in a few degrees.
- A4988 current limit: Vref = I_limit x 8 x Rsense (sense resistor R050/R068/R100).
- A rough motor that reverses at random was bad crimps on its motor wires: check crimps and coil
  pairing first. Never (un)plug motors with 12 V on: it can destroy the A4988.
- Bench commands are typed in the serial monitor (pio device monitor), not the PowerShell terminal.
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
