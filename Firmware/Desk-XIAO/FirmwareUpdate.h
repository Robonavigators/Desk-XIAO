#ifndef DESK_XIAO_FIRMWARE_UPDATE_H
#define DESK_XIAO_FIRMWARE_UPDATE_H
#include "State.h"

void serviceFirmwareUpdate();
bool firmwareUpdateBusy();
bool firmwareInstallBusy();
bool requestFirmwareCheck();
void automaticUpdatesChanged();
bool requestFirmwareInstall();
void firmwareUpdateStatus(JsonDocument& doc);

#endif
