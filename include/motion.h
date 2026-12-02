// X/Y stepper motion: homing, joystick speed control, and travel limits.

#pragma once

void motionBegin();         // set up the drivers
void motionStartHoming();   // start homing both axes
void motionUpdate();        // call every loop; steps the motors

bool motionIsHomed();       // true once both axes are homed

// Set each axis speed as a fraction of max speed (-1.0 to +1.0).
void motionSetVelocity(float xFraction, float yFraction);
