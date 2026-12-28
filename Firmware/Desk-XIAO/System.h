#ifndef DESK_XIAO_SYSTEM_H
#define DESK_XIAO_SYSTEM_H
#include "State.h"

const char* thermalStateText();
void checkThermal();
void deepSleep();
void periodicHealthCheck();

#endif // DESK_XIAO_SYSTEM_H
