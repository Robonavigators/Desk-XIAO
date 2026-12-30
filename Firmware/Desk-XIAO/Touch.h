#ifndef DESK_XIAO_TOUCH_H
#define DESK_XIAO_TOUCH_H
#include "State.h"

extern bool rawTouchLast;
extern bool stableTouch;
void chooseScreen(uint8_t next);
void handleTouch();
void serviceScreenCycle();

#endif // DESK_XIAO_TOUCH_H
