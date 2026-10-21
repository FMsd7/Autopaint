// Arcade joystick (4 on/off microswitches): returns each axis as -1, 0 or +1,
// used by motion as a fraction of max speed.

#pragma once

void joystickBegin();
float joystickX();
float joystickY();
