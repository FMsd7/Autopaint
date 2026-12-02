// Arcade joystick: reads each axis as -1, 0, or +1.

#pragma once

void joystickBegin();   // set up the joystick pins
float joystickX();      // X direction: -1 left, 0 none, +1 right
float joystickY();      // Y direction: -1 down, 0 none, +1 up
