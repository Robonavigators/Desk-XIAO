#ifndef DESK_XIAO_WI_FI_RECOVERY_H
#define DESK_XIAO_WI_FI_RECOVERY_H
#include "State.h"

void initializeMDNS();
void startPortal();
void connectWiFi();
void maintainWiFiRecovery();
void initializeOTA();

#endif // DESK_XIAO_WI_FI_RECOVERY_H
