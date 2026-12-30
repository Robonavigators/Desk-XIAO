#ifndef DESK_XIAO_CONFIG_H
#define DESK_XIAO_CONFIG_H
#include <Arduino.h>

// ======================================================
// HARDWARE PINS
// ======================================================

// XIAO ESP32-S3 pin labels -- NOT raw GPIO numbers.
// TFT_eSPI's driver pins must also be configured in its library setup:
// see config/TFT_eSPI_User_Setup.h in the repository.
// TFT CS=D0, DC=D1, RST=D2, SCLK=D8, MOSI=D10.
#define DHT_PIN         D3
#define TOUCH_PIN       D4
#define BUZZER_PIN      D5

// No discrete LED is fitted. Leave D6, D7 and D9 available.
#define USE_STATUS_LED  0
// Status LED only if you add one later. D6 is currently unallocated.
#define STATUS_LED      D6

// Backlight is fixed ON via TFT BL/LED connected to an appropriate
// 3.3 V supply (if your TFT module supports it). BC558 PWM disabled.
// D6 could be reassigned for PWM backlight after verifying circuit.
#define USE_BC558_PWM   0
#define BACKLIGHT_PIN   D6

#define DISPLAY_W       160
#define DISPLAY_H       128
// Landscape matches the original horizontal 1.8-inch ST7735 panel.
#define DISPLAY_ROTATION 1

constexpr uint32_t WEATHER_INTERVAL = 1800000UL;
constexpr uint32_t SENSOR_INTERVAL = 4000UL;
constexpr uint32_t MQTT_INTERVAL = 30000UL;
constexpr uint32_t MQTT_RETRY = 7000UL;
constexpr uint32_t TOUCH_DEBOUNCE = 35;
constexpr uint32_t DOUBLE_TAP_WINDOW = 330;
constexpr uint32_t LONG_PRESS_TIME = 1000;
constexpr uint32_t MULTITAP_WINDOW = 390;
constexpr uint8_t SCREEN_COUNT = 5;
constexpr uint16_t MAX_AUTO_SWITCH_SECONDS = 300;
constexpr uint8_t QUICK_ACTION_COUNT = 7;
constexpr uint8_t TONE_COUNT = 8;
constexpr uint8_t EMOTION_COUNT = 100;
constexpr uint32_t WEATHER_RETRY_MS = 60000UL;
constexpr float THERMAL_WARM_C = 65.0f;
constexpr float THERMAL_HOT_C = 75.0f;
constexpr float THERMAL_COOL_TO_WARM_C = 68.0f;
constexpr float THERMAL_COOL_TO_NORMAL_C = 57.0f;
constexpr uint32_t THERMAL_DWELL_MS = 12000UL;
constexpr uint32_t MANUAL_SETUP_TIMEOUT_MS = 600000UL;
constexpr uint32_t WIFI_RETRY_MS = 15000UL;
constexpr uint32_t WIFI_RECOVERY_DELAY_MS = 30000UL;
constexpr uint32_t SETUP_FINISH_DELAY_MS = 1800UL;

enum ScreenId : uint8_t {
  SCREEN_CLOCK = 0,
  SCREEN_WEATHER = 1,
  SCREEN_FORECAST = 2,
  SCREEN_ALARMS = 3,
  SCREEN_EYES = 4
};
enum QuickActionId : uint8_t {
  ACTION_WIFI_SETUP = 0,
  ACTION_REFRESH_WEATHER = 1,
  ACTION_ALARMS_MASTER = 2,
  ACTION_ROBOT_EYES = 3,
  ACTION_CLOCK = 4,
  ACTION_RESTART = 5,
  ACTION_EXIT = 6
};

#endif // DESK_XIAO_CONFIG_H
