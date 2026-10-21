// X/Y stepper motion: homing, then velocity control with acceleration
// ramping and soft travel limits.

#pragma once

void motionBegin();
void motionStartHoming();
void motionUpdate();   // call every loop; does the actual stepping

bool motionIsHomed();
bool motionHomingFailed();

// Requested speed per axis as a fraction of max speed, -1.0 to +1.0.
// Ignored until homing has finished.
void motionSetVelocity(float xFraction, float yFraction);
