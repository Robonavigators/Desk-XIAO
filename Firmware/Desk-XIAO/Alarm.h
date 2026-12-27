#pragma once
#include "State.h"

extern bool toneTestActive;
extern uint8_t toneTestSelection;
extern uint32_t toneTestStarted;
void silenceBuzzer();
void stopAlarm();
void startAlarm(int index);
void snoozeAlarm();
void dismissAlarm();
void updateBuzzer();
void initializeBuzzer();
void checkAlarms();
