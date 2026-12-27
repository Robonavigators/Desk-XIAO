#pragma once
#include "State.h"

extern bool pwmAvailable;
extern uint8_t lastNonzeroBrightness;
void applyBrightness(uint8_t brightness);
void initializeBacklight();
void initializeDisplay();
void renderDisplay();
String weatherName(int code, bool owm);
