#ifndef DESK_XIAO_UTILITIES_H
#define DESK_XIAO_UTILITIES_H
#include "State.h"

String htmlEscape(String value);
String urlEncode(const String& value);
bool isValidColor(const String& color);
String mqttTopic(const String& suffix);
String timeLabel(int hour, int minute);
uint16_t accent565();
void initializeIdentity();

#endif // DESK_XIAO_UTILITIES_H
