#include "State.h"

const char* SCREEN_NAMES[SCREEN_COUNT] = {
  "Clock",
  "Weather",
  "Forecast",
  "Alarms",
  "Robot Eyes"
};
const char* QUICK_ACTIONS[QUICK_ACTION_COUNT] = {
  "Wi-Fi Setup",
  "Refresh Weather",
  "Alarms ON/OFF",
  "Robot Eyes",
  "Clock",
  "Restart",
  "Close Menu"
};
const char* TONE_NAMES[TONE_COUNT] = {
  "Platformer", "Quest", "Classic Beep", "Space",
  "Sunrise", "Digital Bell", "Retro Sprint", "Gentle Chime"
};

// ======================================================
// CONSTANTS
// ======================================================

// Fresh random WPA2 passphrase for each setup/recovery session.
char apPassword[17] = {};







// The non-beep patterns below are short, original
// alert sounds, not reproductions of copyrighted songs.

// ======================================================
// SETTINGS
// ======================================================


Settings cfg;


Alarm alarms[10];
uint8_t alarmCount = 0;



WeatherData weather;

// A single background worker owns this snapshot. Only the Arduino loop
// may read or change the live settings, display state and NVS.

QueueHandle_t weatherResults = nullptr;
bool weatherJobRunning = false;
bool weatherRefreshRequested = false;


// ======================================================
// INTERFACE STATE
// ======================================================

uint8_t alarmCursor = 0;
uint8_t forecastCursor = 0;
uint8_t quickCursor = 0;
uint8_t robotExpression = 0;

bool quickMenuOpen = false;
bool restartConfirmation = false;
uint32_t restartConfirmDeadline = 0;

// Firmware-level staged thermal management. Not an absolute silicon safety cut-off.
// Sensor is chip-internal, not room temperature. Values are smoothed to avoid jitter.
// Keep 80 MHz minimum for Wi-Fi, alarm and OTA servicing.
float thermalSmoothedC = NAN;
float thermalLastReadingC = NAN;
bool thermalSensorOK = false;
uint8_t thermalLevel = 0;  // 0 normal, 1 reduced, 2 high throttling
uint32_t thermalLastShift = 0;
uint32_t thermalNormalMHz = 240;


// ======================================================
// OBJECTS
// ======================================================

Preferences prefs;

WebServer web(80);
DNSServer dns;

WiFiClient mqttNetwork;
PubSubClient mqtt(mqttNetwork);

DHT dht(DHT_PIN, DHT11);

TFT_eSPI tft;
TFT_eSprite canvas(&tft);

bool displayReady = false;
bool buzzerReady = false;

String deviceId;
String hostName;
String apSSID;
String mqttBase;

bool portalActive = false;
bool recoveryAPActive = false;
bool setupRequired = false;
bool recoveryDisplayDismissed = false;
bool recoveryTouchDown = false;
uint8_t recoveryTapCount = 0;
uint32_t recoveryTouchStarted = 0, recoveryLastTap = 0;
uint32_t wifiOfflineSince = 0;
uint32_t recoveryConnectedSince = 0;
uint32_t portalOpenedAt = 0;
bool wifiAttemptActive = false;
bool wifiWasConnected = false;
bool trySecondaryNext = false;

bool webStarted = false;
bool wifiOnline = false;
bool mdnsStarted = false;
bool otaStarted = false;
bool scanStarted = false;

bool geoResolved = false;
bool forceSetup = false;

bool mqttDirty = false;
bool requestSleep = false; // Reserved for future alarm-safe power handling.

uint8_t screenIndex = 0;

float roomTemp = NAN;
float roomHumidity = NAN;

uint32_t lastDraw = 0;
uint32_t lastSensor = 0;
uint32_t lastWeather = 0;
uint32_t lastMqttPublish = 0;
uint32_t lastMqttAttempt = 0;
uint32_t lastWifiAttempt = 0;
uint32_t wifiStarted = 0;
uint32_t lastAlarmPoll = 0;
uint32_t lastWebStatus = 0;
uint32_t lastErrorUntil = 0;
String lastDisplayMessage;

// ======================================================
// ALARM AUDIO STATE
// ======================================================

volatile int activeAlarm = -1;
volatile int playingTone = 2;
volatile uint32_t audioToken = 0;

int snoozedAlarm = -1;
uint32_t snoozeDeadline = 0;

portMUX_TYPE alarmMux = portMUX_INITIALIZER_UNLOCKED;


