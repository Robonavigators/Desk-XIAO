#include "App.h"

// ======================================================
// OPTIONAL BC558 BACKLIGHT
// ======================================================

bool pwmAvailable = false;
uint8_t lastNonzeroBrightness = 180;

void applyBrightness(uint8_t brightness) {
  cfg.brightness = brightness;

  if (brightness > 0) {
    lastNonzeroBrightness = brightness;
  }

#if USE_BC558_PWM
  if (pwmAvailable) {
    // PNP transistor: inverted output.
    ledcWrite(
      BACKLIGHT_PIN,
      255 - brightness
    );
  }
#endif

  mqttDirty = true;
}

void initializeBacklight() {
#if USE_BC558_PWM
  pinMode(BACKLIGHT_PIN, OUTPUT);
  digitalWrite(BACKLIGHT_PIN, HIGH);

  pwmAvailable = ledcAttach(
    BACKLIGHT_PIN,
    5000,
    8
  );

  if (pwmAvailable) {
    applyBrightness(cfg.brightness);
  }
#endif
}

// ======================================================
// DISPLAY
// ======================================================


// Choose a contrasting background without changing the selected text color.
static uint16_t displayBackground565() {
  const uint16_t color = accent565();
  static uint16_t cachedColor = 0;
  static uint16_t cachedBackground = TFT_WHITE;
  if (cachedColor != color) {
    const auto linear = [](float value) {
      return value <= 0.04045f ? value / 12.92f
                             : powf((value + 0.055f) / 1.055f, 2.4f);
    };
    const float r = linear(((color >> 11) & 31) / 31.0f);
    const float g = linear(((color >> 5) & 63) / 63.0f);
    const float b = linear((color & 31) / 31.0f);
    const float luminance = 0.2126f * r + 0.7152f * g + 0.0722f * b;
    cachedBackground = luminance < 0.179f ? TFT_WHITE : TFT_BLACK;
    cachedColor = color;
  }
  return cachedBackground;
}

static void setAccentText() {
  canvas.setTextColor(accent565(), displayBackground565());
}

// Keep the splash visible while Wi-Fi starts, without blocking recovery.
static bool startupScreenActive = true;
static uint32_t startupScreenStartedAt = 0;

static void drawStartupScreen() {
  canvas.fillScreen(displayBackground565());
  canvas.setTextFont(1);
  canvas.setTextSize(2);
  setAccentText();
  canvas.drawCentreString("Desk-XIAO", DISPLAY_W / 2, 43, 1);
  canvas.setTextSize(1);
  setAccentText();
  canvas.drawCentreString("Starting...", DISPLAY_W / 2, 75, 1);
  canvas.pushSprite(0, 0);
}

void showDeepSleepScreen() {
  if (!displayReady) return;
  canvas.fillScreen(displayBackground565());
  canvas.setTextFont(1);
  canvas.setTextSize(2);
  setAccentText();
  canvas.drawCentreString("Going to", DISPLAY_W / 2, 27, 1);
  canvas.drawCentreString("Deep Sleep", DISPLAY_W / 2, 49, 1);
  canvas.setTextSize(3);
  setAccentText();
  canvas.drawCentreString("Zzz", DISPLAY_W / 2, 80, 1);
  canvas.setTextSize(1);
  canvas.pushSprite(0, 0);
}

// All captions are clipped with ellipses before reaching the TFT edge.
void printFit(const String& raw, int x, int y, int maxWidth, uint8_t font = 1) {
  canvas.setTextFont(font);
  canvas.setTextSize(1);
  canvas.setTextWrap(false);
  if (maxWidth < 8 || x >= DISPLAY_W) return;
  String out = raw;
  while (out.length() && canvas.textWidth(out) > maxWidth) {
    out.remove(out.length() - 1);
  }
  if (out.length() != raw.length()) {
    while (out.length() && canvas.textWidth(out + "...") > maxWidth) out.remove(out.length() - 1);
    if (canvas.textWidth(out + "...") <= maxWidth) out += "...";
  }
  canvas.setCursor(x, y);
  canvas.print(out);
}

void drawFooter(const String& left, const String& right = "") {
  const int y = DISPLAY_H - 12;
  canvas.drawFastHLine(3, y - 3, DISPLAY_W - 6, accent565());
  setAccentText();
  printFit(left, 5, y, right.isEmpty() ? DISPLAY_W - 10 : DISPLAY_W - 57);
  if (!right.isEmpty()) printFit(right, DISPLAY_W - 51, y, 48);
}

void drawHeader(const char* title) {
  canvas.fillScreen(displayBackground565());
  uint16_t accent = accent565();
  canvas.drawFastHLine(0, 20, DISPLAY_W, accent);
  setAccentText();
  printFit(title, 5, 6, DISPLAY_W - 10);
}

void drawClock() {
  drawHeader("DESK-XIAO");
  struct tm now;
  const bool valid = cfg.timezoneReady && getLocalTime(&now, 2);
  setAccentText();
  canvas.setTextFont(1);
  canvas.setTextSize(2);
  canvas.setCursor(6, 32);
  canvas.print(valid ? timeLabel(now.tm_hour, now.tm_min) : String("--:--"));
  canvas.setTextSize(1);
  char date[24] = "Syncing location";
  if (valid) strftime(date, sizeof(date), "%a %d %b %Y", &now);
  printFit(String(date), 7, 60, DISPLAY_W - 14);
  String temp = isfinite(roomTemp) ? String(roomTemp,1) + " C" : "--";
  String rh = isfinite(roomHumidity) ? String(roomHumidity,0) + "%" : "--";
  setAccentText();
  printFit("Room: " + temp, 7, 79, 90);
  printFit("RH: " + rh, 99, 79, 58);
  drawFooter(wifiOnline ? "Wi-Fi connected" : "Wi-Fi offline");
}

String weatherName(int code, bool owm) {
  if (owm) {
    if (code >= 200 && code < 300)
      return "Thunderstorm";

    if (code >= 300 && code < 600)
      return "Rain";

    if (code >= 600 && code < 700)
      return "Snow";

    if (code >= 700 && code < 800)
      return "Haze";

    if (code == 800)
      return "Clear";

    if (code > 800)
      return "Cloudy";
  } else {
    if (code == 0) return "Clear";
    if (code <= 3) return "Partly cloudy";
    if (code <= 48) return "Fog";
    if (code <= 67) return "Rain";
    if (code <= 77) return "Snow";
    if (code <= 82) return "Showers";
    if (code >= 95) return "Thunderstorm";
  }

  return "Unknown";
}

void drawWeather() {
  drawHeader("WEATHER");
  setAccentText();
  printFit(cfg.city.isEmpty() ? String("Set location in setup") : cfg.city, 6, 28, DISPLAY_W - 12);
  canvas.setTextFont(1);
  canvas.setTextSize(2);
  canvas.setCursor(6, 44);
  if (weather.currentReady) canvas.print(String(weather.temperature, 1) + " C");
  else canvas.print("-- C");
  canvas.setTextSize(1);
  if (weather.currentReady) {
    printFit(weatherName(weather.code, weather.usingOWM), 7, 76, DISPLAY_W - 14);
    printFit("Wind: " + String(weather.wind,0) + " km/h", 7, 91, DISPLAY_W - 14);
    drawFooter(weather.provider);
  } else {
    printFit("Weather unavailable", 7, 80, DISPLAY_W - 14);
    drawFooter("Check Wi-Fi / location");
  }
}

void drawForecast() {
  drawHeader("3-DAY FORECAST");
  setAccentText();
  if (!weather.forecastReady) {
    printFit("Waiting for forecast...", 6, 53, DISPLAY_W - 12);
    drawFooter("Requires internet");
    return;
  }
  for (int i=0; i<3; ++i) {
    int y = 27 + i*27;
    bool current = (i == forecastCursor);
    if (current) canvas.drawRoundRect(3, y-2, DISPLAY_W-6, 25, 4, accent565());
    setAccentText();
    printFit(String(current ? "> " : "  ") + weather.days[i].date, 6, y+2, 86);
    printFit("H" + String(weather.days[i].high,0) + " L" + String(weather.days[i].low,0), 91, y+2, DISPLAY_W - 97);
  }
  drawFooter("H = high   L = low", "C");
}

void drawAlarmList() {
  drawHeader("ALARMS");
  setAccentText();
  if (!alarmCount) {
    printFit("No alarms created", 7, 47, DISPLAY_W - 14);
    printFit("Use setup portal", 7, 64, DISPLAY_W - 14);
    drawFooter("Double tap: select");
    return;
  }
  // Up to ten alarms, five per page. Selection automatically scrolls.
  const int PER_PAGE = 5;
  int page = alarmCursor / PER_PAGE;
  int first = page * PER_PAGE;
  for (int slot = 0; slot < PER_PAGE && first+slot < alarmCount; ++slot) {
    int i = first + slot, y = 25 + slot*16;
    bool selected = (i == alarmCursor);
    if (selected) canvas.drawRoundRect(3,y-1,DISPLAY_W-6,15,3,accent565());
    setAccentText();
    printFit(String(selected ? ">" : " ") + String(i+1) + "  " + timeLabel(alarms[i].hour,alarms[i].minute), 5, y+2, DISPLAY_W-56);
    printFit(alarms[i].enabled && cfg.alarmsMaster ? "ON" : "OFF", DISPLAY_W-37, y+2, 34);
  }
  drawFooter("Tap: next", String(page+1) + "/" + String((alarmCount+4)/5));
}

void drawRobotEyes() {
  canvas.fillScreen(displayBackground565());
  const int cx = DISPLAY_W/2, cy = 52;
  const int movement = (int)(sinf(millis()*0.0024f) * 7.0f);
  const bool blink = millis()%5200 < 150;
  uint16_t color = accent565();
  const int eyeW=46, eyeH=49, gap=22;
  const int left=cx-gap/2-eyeW, right=cx+gap/2;
  if (blink) {
    canvas.fillRoundRect(left,cy,eyeW,5,2,color);
    canvas.fillRoundRect(right,cy,eyeW,5,2,color);
  } else {
    canvas.fillRoundRect(left,cy-eyeH/2,eyeW,eyeH,12,color);
    canvas.fillRoundRect(right,cy-eyeH/2,eyeW,eyeH,12,color);
    canvas.fillCircle(left+eyeW/2+movement,cy,10,displayBackground565());
    canvas.fillCircle(right+eyeW/2+movement,cy,10,displayBackground565());
  }
  setAccentText();
  const char* message = robotExpression == 0 ? "HELLO!" : robotExpression == 1 ? "HAPPY!" : robotExpression == 2 ? "SLEEPY" : "CURIOUS";
  printFit(message, 55, 91, 90);
  drawFooter("Tap: next screen");
}

// ======================================================
// QUICK ACTIONS
// ======================================================

void drawQuickMenu() {
  drawHeader("QUICK ACTIONS");
  int first = quickCursor >= 5 ? quickCursor - 4 : 0;
  for(int slot=0;slot<5;slot++) {
    int i=first+slot;
    if (i >= QUICK_ACTION_COUNT) break;
    int y=25+slot*16;
    bool selected=(i==quickCursor);
    if (selected) canvas.drawRoundRect(3,y-1,DISPLAY_W-6,15,3,accent565());
    setAccentText();
    printFit(QUICK_ACTIONS[i],8,y+2,DISPLAY_W-15);
  }
  drawFooter(restartConfirmation ? "Double tap: restart" : "Double tap: select");
}

void drawRingingAlarm() {
  drawHeader("ALARM RINGING");
  if(activeAlarm<0 || activeAlarm>=alarmCount) return;
  setAccentText();
  canvas.setTextFont(1);
  canvas.setTextSize(2);
  canvas.setCursor(7,37);
  canvas.print(timeLabel(alarms[activeAlarm].hour,alarms[activeAlarm].minute));
  canvas.setTextSize(1);
  setAccentText();
  printFit("Tap: Stop",8,79,DISPLAY_W-16);
  printFit("2 taps: Snooze",8,96,DISPLAY_W-16);
  drawFooter("Hold disabled");
}

void renderDisplay() {
  if (!displayReady) return;
  if (startupScreenActive) {
    if (activeAlarm < 0 &&
        (millis() - startupScreenStartedAt < 1200UL ||
         (!portalActive && WiFi.status() != WL_CONNECTED))) {
      return; // Splash is already drawn; keep the main loop running.
    }
    startupScreenActive = false;
  }
  canvas.setTextFont(1);
  canvas.setTextSize(1);
  canvas.setTextWrap(false);
  if (recoveryAPActive && !recoveryDisplayDismissed && activeAlarm < 0 &&
      (setupRequired || WiFi.status() != WL_CONNECTED)) {
    drawHeader(setupRequired ? "WI-FI SETUP" : "WI-FI RECOVERY");
    setAccentText();
    canvas.setTextSize(1);
    printFit("Connect to hotspot:", 6, 27, DISPLAY_W-12);
    printFit(apSSID, 6, 43, DISPLAY_W-12);
    setAccentText();
    printFit(String("Key: ") + apPassword, 6, 61, DISPLAY_W-12);
    setAccentText();
    printFit("Open 192.168.4.1", 6, 80, DISPLAY_W-12);
    drawFooter("3 taps hide / hold show");
    canvas.pushSprite(0, 0);
    return;
  }

  canvas.setTextFont(1);
  canvas.setTextSize(1);
  canvas.setTextWrap(false);

  if (activeAlarm >= 0) {
    drawRingingAlarm();
  } else if (quickMenuOpen) {
    drawQuickMenu();
  } else {
    switch (screenIndex) {
      case SCREEN_CLOCK: drawClock(); break;
      case SCREEN_WEATHER: drawWeather(); break;
      case SCREEN_FORECAST: drawForecast(); break;
      case SCREEN_ALARMS: drawAlarmList(); break;
      case SCREEN_EYES: drawRobotEyes(); break;
    }
  }

  canvas.pushSprite(0, 0);
}

void initializeDisplay() {
  tft.init();
  tft.setRotation(DISPLAY_ROTATION);
  tft.fillScreen(displayBackground565());

  canvas.setColorDepth(16);

  displayReady =
    canvas.createSprite(
      DISPLAY_W,
      DISPLAY_H
    ) != nullptr;

  if (!displayReady) {
    canvas.setColorDepth(8);

    displayReady =
      canvas.createSprite(
        DISPLAY_W,
        DISPLAY_H
      ) != nullptr;
  }

  if (!displayReady) {
    Serial.println("TFT sprite allocation failed");

    tft.setTextColor(accent565(), displayBackground565());
    tft.setCursor(4, 20);
    tft.print("Display RAM error");
  } else {
    startupScreenActive = true;
    startupScreenStartedAt = millis();
    drawStartupScreen();
  }
}
