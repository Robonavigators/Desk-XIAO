#ifndef DESK_XIAO_DISPLAY_H
#define DESK_XIAO_DISPLAY_H
#include "State.h"

extern bool pwmAvailable;
extern uint8_t lastNonzeroBrightness;
void applyBrightness(uint8_t brightness);
void initializeBacklight();
void initializeDisplay();
void renderDisplay();
bool displayStartupActive();
void showDeepSleepScreen();
String weatherName(int code, bool owm);

#endif // DESK_XIAO_DISPLAY_H
