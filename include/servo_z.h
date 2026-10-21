// Z axis: servo lifts/lowers the brush. Holding Z-UP / Z-DOWN moves it
// gradually between SERVO_DOWN_DEG and SERVO_UP_DEG.

#pragma once

#include <stdint.h>

void servoZBegin();
void servoZUpdate();     // call every loop; non-blocking
uint8_t servoZAngle();   // current servo angle, degrees
