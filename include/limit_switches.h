// Limit switches: one per axis at the home end.

#pragma once

void limitSwitchesBegin();   // set up the switch pins
bool xLimitPressed();        // true while the X switch is pressed
bool yLimitPressed();        // true while the Y switch is pressed
