// Z axis: servo raises and lowers the brush with the Z-UP / Z-DOWN buttons.

#pragma once

#include <stdint.h>

void servoZBegin();      // set up the servo and buttons, lift the brush
void servoZUpdate();     // call every loop; moves the servo while a button is held
uint8_t servoZAngle();   // current servo angle, degrees
