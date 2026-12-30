#ifndef DESK_XIAO_STATE_H
#define DESK_XIAO_STATE_H
#include "Config.h"

#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include <PubSubClient.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include <TFT_eSPI.h>
#include <esp_sleep.h>
#include <driver/gpio.h>
#include <time.h>
#include <math.h>
#include <esp_random.h>
#include <esp_mac.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>
#include <new>


struct Settings {
  String ssid;
  String wifiPassword;
  String ssid2;
  String wifiPassword2;

  String city;
  String region;
  String country;
  String accent = "#0484f8";

  // Stored permanently in ESP32 NVS.
  String weatherKey;

  String mqttHost;
  String mqttUser;
  String mqttPassword;

  String otaPassword;

  uint16_t mqttPort = 1883;

  bool hour24 = true;
  bool alarmsMaster = true;
  bool automaticUpdates = true;
  uint16_t autoSwitchSeconds = 0; // 0 keeps manual screen switching
  int8_t emotionMode = -1; // -1: automatic; 0-99: fixed face
  uint8_t emotionIntervalSeconds = 5;

  uint8_t brightness = 180;

  float latitude = NAN;
  float longitude = NAN;

  // Offset is valid only after a trusted weather response.
  long utcOffset = 0;
  bool timezoneReady = false;
};
struct Alarm {
  bool enabled = true;
  uint8_t hour = 7;
  uint8_t minute = 0;
  uint8_t tone = 2;

  int lastDay = -1;
};
struct ForecastDay {
  String date;
  float high = NAN;
  float low = NAN;
};
struct WeatherData {
  float temperature = NAN;
  float wind = NAN;

  int code = -1;
  bool usingOWM = false;

  bool currentReady = false;
  bool forecastReady = false;

  String provider;

  ForecastDay days[3];
};
struct WeatherJob {
  String city, region, country, weatherKey;
  float latitude = NAN;
  float longitude = NAN;
  long utcOffset = 0;
  bool timezoneReady = false;
  bool geoResolved = false;
  bool timezoneReceived = false;
  WeatherData weather;
};

extern char apPassword[17];
extern Settings cfg;
extern Alarm alarms[10];
extern uint8_t alarmCount;
extern WeatherData weather;
extern QueueHandle_t weatherResults;
extern bool weatherJobRunning;
extern bool weatherRefreshRequested;
extern uint8_t alarmCursor;
extern uint8_t forecastCursor;
extern uint8_t quickCursor;
extern uint8_t robotExpression;
extern bool quickMenuOpen;
extern bool restartConfirmation;
extern uint32_t restartConfirmDeadline;
extern float thermalSmoothedC;
extern float thermalLastReadingC;
extern bool thermalSensorOK;
extern uint8_t thermalLevel;
extern uint32_t thermalLastShift;
extern uint32_t thermalNormalMHz;
extern Preferences prefs;
extern WebServer web;
extern DNSServer dns;
extern WiFiClient mqttNetwork;
extern PubSubClient mqtt;
extern TFT_eSPI tft;
extern TFT_eSprite canvas;
extern bool displayReady;
extern bool buzzerReady;
extern String deviceId;
extern String hostName;
extern String apSSID;
extern String mqttBase;
extern bool portalActive;
extern bool recoveryAPActive;
extern bool setupRequired;
extern bool recoveryDisplayDismissed;
extern bool recoveryTouchDown;
extern uint8_t recoveryTapCount;
extern uint32_t recoveryTouchStarted;
extern uint32_t recoveryLastTap;
extern uint32_t wifiOfflineSince;
extern uint32_t recoveryConnectedSince;
extern uint32_t portalOpenedAt;
extern bool wifiAttemptActive;
extern bool wifiWasConnected;
extern bool trySecondaryNext;
extern bool webStarted;
extern bool wifiOnline;
extern bool mdnsStarted;
extern bool otaStarted;
extern bool scanStarted;
extern bool geoResolved;
extern bool forceSetup;
extern bool mqttDirty;
extern bool requestSleep;
extern uint8_t screenIndex;
extern uint32_t lastDraw;
extern uint32_t lastThermalCheck;
extern uint32_t lastWeather;
extern uint32_t lastMqttPublish;
extern uint32_t lastMqttAttempt;
extern uint32_t lastWifiAttempt;
extern uint32_t wifiStarted;
extern uint32_t lastAlarmPoll;
extern uint32_t lastWebStatus;
extern uint32_t lastErrorUntil;
extern String lastDisplayMessage;
extern volatile int activeAlarm;
extern volatile int playingTone;
extern volatile uint32_t audioToken;
extern int snoozedAlarm;
extern uint32_t snoozeDeadline;
extern portMUX_TYPE alarmMux;
extern const char* SCREEN_NAMES[SCREEN_COUNT];
extern const char* QUICK_ACTIONS[QUICK_ACTION_COUNT];
extern const char* TONE_NAMES[TONE_COUNT];

#endif // DESK_XIAO_STATE_H
