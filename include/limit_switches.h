// Limit switches: wired to ground, LOW = pressed.
// (Not named limits.h: that would shadow the standard C header <limits.h>.)

#pragma once

void limitSwitchesBegin();
bool xLimitPressed();
bool yLimitPressed();
