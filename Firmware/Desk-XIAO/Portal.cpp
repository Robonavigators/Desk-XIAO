#include "App.h"

#include "Dashboard.h"

// ======================================================
// WEB API
// ======================================================

bool setupClientAuthorized() {
  if (!portalActive) return false;
  return web.client().localIP() == WiFi.softAPIP();
}

// Expression control is the only LAN write operation. Require the local
// Wi-Fi interface and same subnet; setup clients can use the hotspot.
bool emotionClientAuthorized() {
  if (setupClientAuthorized()) return true;
  if (!wifiOnline || web.client().localIP() != WiFi.localIP()) return false;
  const uint32_t mask = uint32_t(WiFi.subnetMask());
  return mask != 0 &&
    (uint32_t(web.client().remoteIP()) & mask) == (uint32_t(WiFi.localIP()) & mask);
}

bool setupWriteAuthorized() {
  return setupClientAuthorized() &&
    web.header("X-Desk-XIAO-Request") == "1";
}

void handleConfigAPI() {
  if (!setupClientAuthorized()) {
    web.send(403, "text/plain", "Setup only");
    return;
  }

  JsonDocument doc;

  doc["ssid"] = cfg.ssid;
  doc["ssid2"] = cfg.ssid2;
  doc["city"] = cfg.city;
  doc["region"] = cfg.region;
  doc["country"] = cfg.country;
  doc["accent"] = cfg.accent;
  doc["hour24"] = cfg.hour24;
  doc["autoSwitchSeconds"] = cfg.autoSwitchSeconds;

  doc["mqttHost"] = cfg.mqttHost;
  doc["mqttUser"] = cfg.mqttUser;
  doc["mqttPort"] = cfg.mqttPort;

  // Never return the actual API key.
  doc["weatherKeySaved"] =
    !cfg.weatherKey.isEmpty();

  JsonArray list =
    doc["alarms"].to<JsonArray>();

  for (int i = 0; i < alarmCount; i++) {
    JsonObject a = list.add<JsonObject>();

    char timeText[6];

    snprintf(
      timeText,
      sizeof(timeText),
      "%02u:%02u",
      alarms[i].hour,
      alarms[i].minute
    );

    a["time"] = timeText;
    a["tone"] = alarms[i].tone;
    a["enabled"] = alarms[i].enabled;
  }

  String response;
  serializeJson(doc, response);

  web.sendHeader("Cache-Control", "no-store");
  web.send(200, "application/json", response);
}

void handleWiFiScan() {
  if (!setupClientAuthorized()) {
    web.send(403, "text/plain", "Setup only");
    return;
  }

  if (!scanStarted) {
    WiFi.scanDelete();

    WiFi.scanNetworks(true, true);

    scanStarted = true;

    web.send(
      202,
      "application/json",
      "{\"scanning\":true}"
    );

    return;
  }

  int count = WiFi.scanComplete();

  if (count == WIFI_SCAN_RUNNING) {
    web.send(
      202,
      "application/json",
      "{\"scanning\":true}"
    );

    return;
  }

  if (count < 0) {
    scanStarted = false;

    web.send(
      503,
      "application/json",
      "{\"error\":\"scan failed\"}"
    );

    return;
  }

  JsonDocument doc;
  JsonArray networks =
    doc["networks"].to<JsonArray>();

  for (int i = 0; i < count; i++) {
    String ssid = WiFi.SSID(i);

    if (ssid.isEmpty()) continue;

    JsonObject network =
      networks.add<JsonObject>();

    network["ssid"] = ssid;
    network["rssi"] = WiFi.RSSI(i);

    network["secure"] =
      WiFi.encryptionType(i) != WIFI_AUTH_OPEN;
  }

  WiFi.scanDelete();
  scanStarted = false;

  String response;
  serializeJson(doc, response);

  web.sendHeader("Cache-Control", "no-store");
  web.send(200, "application/json", response);
}

void handleSave() {
  if (!setupWriteAuthorized()) {
    web.send(403, "text/plain", "Setup only");
    return;
  }

  if (firmwareInstallBusy()) { web.send(409, "text/plain", "Firmware update in progress"); return; }

  String ssid = web.arg("ssid");
  String city = web.arg("city");
  String region = web.arg("region");
  String country = web.arg("country");
  city.trim();
  region.trim();
  country.trim();
  String color = web.arg("accent");

  if (
    ssid.isEmpty() ||
    ssid.length() > 32 ||
    city.isEmpty() ||
    city.length() > 80 ||
    region.length() > 80 ||
    country.isEmpty() ||
    country.length() > 80 ||
    !isValidColor(color)
  ) {
    web.send(
      400,
      "text/plain",
      "Invalid Wi-Fi, location or display color"
    );

    return;
  }

  int requestedCount =
    web.arg("alarmCount").toInt();

  if (
    requestedCount < 0 ||
    requestedCount > 10
  ) {
    web.send(
      400,
      "text/plain",
      "Invalid alarm count"
    );

    return;
  }

  // Missing fields from older dashboards retain the stored interval.
  uint16_t autoSwitchSeconds = cfg.autoSwitchSeconds;
  if (web.hasArg("autoSwitchSeconds")) {
    const String value = web.arg("autoSwitchSeconds");
    bool valid = !value.isEmpty() && value.length() <= 3;
    for (unsigned i = 0; valid && i < value.length(); ++i) {
      if (value[i] < '0' || value[i] > '9') valid = false;
    }
    const long seconds = value.toInt();
    if (!valid || seconds < 0 || seconds > MAX_AUTO_SWITCH_SECONDS) {
      web.send(400, "text/plain", "Invalid auto mode switching time (0-300 seconds)");
      return;
    }
    autoSwitchSeconds = uint16_t(seconds);
  }

  // Validate new alarms before committing changes.
  Alarm updated[10];

  for (int i = 0; i < requestedCount; i++) {
    String key = String(i);

    int hour = -1;
    int minute = -1;

    String input = web.arg("t" + key);

    if (
      sscanf(
        input.c_str(),
        "%d:%d",
        &hour,
        &minute
      ) != 2 ||
      hour < 0 || hour > 23 ||
      minute < 0 || minute > 59
    ) {
      web.send(
        400,
        "text/plain",
        "Invalid alarm time"
      );

      return;
    }

    int tone =
      web.arg("tone" + key).toInt();

    if (tone < 0 || tone >= TONE_COUNT) {
      web.send(
        400,
        "text/plain",
        "Invalid alarm tone"
      );

      return;
    }

    updated[i].hour = hour;
    updated[i].minute = minute;
    updated[i].tone = tone;

    updated[i].enabled =
      web.hasArg("e" + key);
  }

  if (web.arg("ssid2").length() > 32) {
    web.send(400, "text/plain", "Invalid backup Wi-Fi SSID");
    return;
  }
  const bool locationChanged = city != cfg.city || region != cfg.region || country != cfg.country;
  if (ssid != cfg.ssid) cfg.wifiPassword = "";
  if (web.arg("ssid2") != cfg.ssid2) cfg.wifiPassword2 = "";
  cfg.ssid = ssid;
  cfg.ssid2 = web.arg("ssid2");
  if (cfg.ssid2.isEmpty()) cfg.wifiPassword2 = "";
  else if (!web.arg("wifi2").isEmpty()) cfg.wifiPassword2 = web.arg("wifi2");
  cfg.city = city;
  cfg.region = region;
  cfg.country = country;
  cfg.accent = color;

  if (!web.arg("wifi").isEmpty()) {
    cfg.wifiPassword = web.arg("wifi");
  }

  cfg.hour24 =
    web.arg("hour24") == "1";
  cfg.autoSwitchSeconds = autoSwitchSeconds;

  if (web.hasArg("clearowm")) {
    cfg.weatherKey = "";
  } else if (!web.arg("owm").isEmpty()) {
    cfg.weatherKey = web.arg("owm");
    cfg.weatherKey.trim();
  }

  cfg.mqttHost = web.arg("mhost");
  cfg.mqttUser = web.arg("muser");

  int mqttPort =
    web.arg("mport").toInt();

  cfg.mqttPort =
    mqttPort >= 1 && mqttPort <= 65535
      ? mqttPort
      : 1883;

  if (web.hasArg("clearmqtt")) {
    cfg.mqttPassword = "";
  } else if (!web.arg("mpass").isEmpty()) {
    cfg.mqttPassword = web.arg("mpass");
  }

  if (web.hasArg("clearota")) {
    cfg.otaPassword = "";
  } else if (!web.arg("otapass").isEmpty()) {
    cfg.otaPassword = web.arg("otapass");
  }

  alarmCount = requestedCount;

  for (int i = 0; i < 10; i++) {
    alarms[i] = updated[i];
  }

  if (locationChanged) {
    geoResolved = false;
    cfg.timezoneReady = false;
    cfg.latitude = NAN;
    cfg.longitude = NAN;
    cfg.utcOffset = 0;
  }

  saveSettings();

  web.send(
    200,
    "text/html",
    "<h2>Settings saved. Desk-XIAO is restarting.</h2>"
  );

  delay(700);
  ESP.restart();
}

void handleStatusPage() {
  web.send_P(200, "text/html", PORTAL_HTML);
}

void configureRoutes() {
  const char* headers[] = {"X-Desk-XIAO-Request"};
  web.collectHeaders(headers, 1);
  web.on("/", HTTP_GET, handleStatusPage);

  web.on("/dashboard", HTTP_GET, handleStatusPage);
  web.on("/api/config", HTTP_GET, handleConfigAPI);
  web.on("/api/scan", HTTP_GET, handleWiFiScan);
  web.on("/save", HTTP_POST, handleSave);
  web.on("/api/firmware/automatic", HTTP_POST, []() {
    if (!setupWriteAuthorized()) { web.send(403, "text/plain", "Setup hotspot only"); return; }
    if (firmwareInstallBusy()) { web.send(409, "text/plain", "Firmware update in progress"); return; }
    String value = web.arg("enabled");
    if (value != "0" && value != "1") { web.send(400, "text/plain", "Invalid update preference"); return; }
    const bool enabled = value == "1";
    if (enabled != cfg.automaticUpdates) {
      if (!saveAutomaticUpdates(enabled)) { web.send(500, "text/plain", "Could not save update preference"); return; }
      automaticUpdatesChanged();
    }
    web.sendHeader("Cache-Control", "no-store");
    web.send(200, "application/json", enabled ?
      "{\"automaticUpdates\":true}" : "{\"automaticUpdates\":false}");
  });
  web.on("/api/emotion", HTTP_POST, []() {
    if (!emotionClientAuthorized() || web.header("X-Desk-XIAO-Request") != "1") {
      web.send(403, "text/plain", "Local dashboard only"); return;
    }
    if (firmwareInstallBusy() || activeAlarm >= 0 || !displayReady) {
      web.send(409, "text/plain", "Wait for the alarm or firmware update to finish"); return;
    }
    const String value = web.arg("id");
    const bool automatic = value == "-1";
    if (!automatic && (value.isEmpty() || value.length() > 2)) {
      web.send(400, "text/plain", "Invalid emotion"); return;
    }
    if (!automatic) {
      for (unsigned i = 0; i < value.length(); ++i) {
        if (value[i] < '0' || value[i] > '9') {
          web.send(400, "text/plain", "Invalid emotion"); return;
        }
      }
    }
    const int id = automatic ? -1 : value.toInt();
    if (id < -1 || id >= EMOTION_COUNT) {
      web.send(400, "text/plain", "Invalid emotion"); return;
    }
    if (recoveryAPActive && !recoveryDisplayDismissed &&
        (setupRequired || WiFi.status() != WL_CONNECTED)) {
      if (!setupClientAuthorized()) {
        web.send(409, "text/plain", "Join the setup hotspot to dismiss recovery"); return;
      }
      // A deliberate selection from the setup page dismisses only the screen,
      // never the recovery access point or reconnection service.
    }
    if (!selectEmotionMode(id, true)) {
      web.send(500, "text/plain", "Could not save emotion mode"); return;
    }
    if (recoveryAPActive && !recoveryDisplayDismissed &&
        (setupRequired || WiFi.status() != WL_CONNECTED)) recoveryDisplayDismissed = true;
    JsonDocument doc;
    doc["emotionMode"] = cfg.emotionMode;
    doc["emotionInterval"] = cfg.emotionIntervalSeconds;
    doc["emotionId"] = robotExpression;
    doc["emotionName"] = emotionName(robotExpression);
    String response;
    serializeJson(doc, response);
    web.sendHeader("Cache-Control", "no-store");
    web.send(200, "application/json", response);
  });
  web.on("/api/emotion/interval", HTTP_POST, []() {
    if (!emotionClientAuthorized() || web.header("X-Desk-XIAO-Request") != "1") {
      web.send(403, "text/plain", "Local dashboard only"); return;
    }
    if (firmwareInstallBusy() || activeAlarm >= 0 || !displayReady) {
      web.send(409, "text/plain", "Wait for the alarm or firmware update to finish"); return;
    }
    const String raw = web.arg("seconds");
    const long seconds = raw.toInt();
    if (seconds < 1 || seconds > 60 || raw != String(seconds)) {
      web.send(400, "text/plain", "Choose 1 to 60 seconds"); return;
    }
    if (cfg.emotionMode >= 0) {
      web.send(400, "text/plain", "Select Automatic first"); return;
    }
    if (!setEmotionInterval(uint8_t(seconds))) {
      web.send(500, "text/plain", "Could not save interval"); return;
    }
    JsonDocument doc;
    doc["emotionInterval"] = cfg.emotionIntervalSeconds;
    String response;
    serializeJson(doc, response);
    web.sendHeader("Cache-Control", "no-store");
    web.send(200, "application/json", response);
  });
  web.on("/api/firmware/check", HTTP_POST, []() {
    if (!setupWriteAuthorized()) { web.send(403, "text/plain", "Setup hotspot only"); return; }
    if (!requestFirmwareCheck()) { web.send(409, "text/plain", "Update check unavailable"); return; }
    web.send(202, "text/plain", "Checking for updates");
  });
  web.on("/api/firmware/update", HTTP_POST, []() {
    if (!setupWriteAuthorized()) { web.send(403, "text/plain", "Setup hotspot only"); return; }
    if (!requestFirmwareInstall()) { web.send(409, "text/plain", "Update unavailable; wait for Wi-Fi, clock and alarms"); return; }
    web.send(202, "text/plain", "Firmware update started");
  });
  // Test a physical PWM alarm sound only while configuration is authorized.
  web.on("/api/buzzer/test", HTTP_POST, []() {
    if (!setupWriteAuthorized()) { web.send(403, "text/plain", "Setup hotspot only"); return; }
    if (firmwareInstallBusy()) { web.send(409, "text/plain", "Firmware update in progress"); return; }
    if (!buzzerReady) { web.send(503, "text/plain", "Buzzer is unavailable"); return; }
    if (activeAlarm >= 0) { web.send(409, "text/plain", "An alarm is already ringing"); return; }
    String text = web.arg("tone");
    if (text.length() != 1 || text[0] < '0' || text[0] >= '0' + TONE_COUNT) {
      web.send(400, "text/plain", "Invalid sound"); return;
    }
    toneTestSelection = text[0] - '0';
    toneTestStarted = millis();
    toneTestActive = true;
    audioToken++;
    web.send(200, "text/plain", String("Playing ") + TONE_NAMES[toneTestSelection] + " on the buzzer for 5 seconds");
  });

  // Send the exact rendered sprite, in little-endian RGB565.
  // The synchronous WebServer and renderer run in the same loop.
  web.on("/api/screen", HTTP_GET, []() {
    if (recoveryAPActive && !setupClientAuthorized()) { web.send(403, "text/plain", "Setup screen private"); return; }
    if (!displayReady || DISPLAY_W != 160 || DISPLAY_H != 128) {
      web.send(503, "text/plain", "Screen unavailable");
      return;
    }
    constexpr size_t bytes = 160 * 128 * 2;
    uint8_t* frame = static_cast<uint8_t*>(ps_malloc(bytes));
    if (!frame) frame = static_cast<uint8_t*>(malloc(bytes));
    if (!frame) {
      web.send(503, "text/plain", "Screen memory unavailable");
      return;
    }
    for (int y = 0; y < 128; ++y) {
      for (int x = 0; x < 160; ++x) {
        const uint16_t pixel = canvas.readPixel(x, y);
        const size_t pos = (y * 160 + x) * 2;
        frame[pos] = static_cast<uint8_t>(pixel);
        frame[pos + 1] = static_cast<uint8_t>(pixel >> 8);
      }
    }
    web.sendHeader("Cache-Control", "no-store");
    web.setContentLength(bytes);
    web.send(200, "application/octet-stream", "");
    web.sendContent(reinterpret_cast<const char*>(frame), bytes);
    free(frame);
  });

  web.on("/api/status", HTTP_GET, []() {
    JsonDocument doc;

    firmwareUpdateStatus(doc);
    doc["device"] = deviceId;
    doc["emotionId"] = robotExpression;
    doc["emotionName"] = emotionName(robotExpression);
    doc["emotionCount"] = EMOTION_COUNT;
    doc["emotionMode"] = cfg.emotionMode;
    doc["emotionInterval"] = cfg.emotionIntervalSeconds;
    doc["emotionControl"] = emotionClientAuthorized() && displayReady;
    doc["emotionVisible"] = displayReady && screenIndex == SCREEN_EYES &&
      !quickMenuOpen && activeAlarm < 0 &&
      !(recoveryAPActive && !recoveryDisplayDismissed &&
        (setupRequired || WiFi.status() != WL_CONNECTED));
    doc["accent"] = cfg.accent;
    doc["autoSwitchSeconds"] = cfg.autoSwitchSeconds;
    doc["wifi"] = wifiOnline;
    doc["mqtt"] = mqtt.connected();
    doc["quickActionsOpen"] = quickMenuOpen;
    doc["wifiRssi"] = wifiOnline ? WiFi.RSSI() : -127;
    doc["freeHeap"] = ESP.getFreeHeap();
    doc["cpuMHz"] = getCpuFrequencyMhz();
    if (thermalSensorOK && isfinite(thermalSmoothedC)) doc["thermalTemp"] = thermalSmoothedC;
    doc["thermalLevel"] = thermalLevel;
    doc["thermalState"] = thermalStateText();
    doc["thermalLimitMhz"] = getCpuFrequencyMhz();
    doc["thermalSensorOk"] = thermalSensorOK;
    doc["cpuCores"] = 2; // XIAO ESP32-S3 dual-core
    const float chipTemperature = thermalLastReadingC;
    if (isfinite(chipTemperature)) doc["chipTemp"] = chipTemperature;
    doc["totalHeap"] = ESP.getHeapSize();
    doc["minFreeHeap"] = ESP.getMinFreeHeap();
    doc["totalPsram"] = ESP.getPsramSize();
    doc["freePsram"] = ESP.getFreePsram();
    doc["flashSize"] = ESP.getFlashChipSize();
    doc["freeSketchSpace"] = ESP.getFreeSketchSpace();
    doc["sdk"] = ESP.getSdkVersion();
    doc["wifiSsid"] = wifiOnline ? WiFi.SSID() : "";
    doc["city"] = cfg.city;
    doc["region"] = cfg.region;
    doc["country"] = cfg.country;
    doc["locationResolved"] = geoResolved;
    doc["buzzerReady"] = buzzerReady;
    doc["localIp"] = wifiOnline ? WiFi.localIP().toString() : "";
    doc["recovery"] = recoveryAPActive;
    doc["portalActive"] = setupClientAuthorized();
    doc["apSsid"] = apSSID;
    doc["offlineSeconds"] = wifiOnline || !wifiOfflineSince ? 0 : (millis() - wifiOfflineSince) / 1000UL;
    doc["alarmRinging"] = activeAlarm >= 0;
    doc["uptimeSeconds"] = millis() / 1000;
    // Additional read-only fields consumed by the web dashboard.
    doc["screenMirror"] = displayReady && DISPLAY_W == 160 && DISPLAY_H == 128 && (!recoveryAPActive || setupClientAuthorized());
    if (recoveryAPActive) doc["apIp"] = WiFi.softAPIP().toString();
    struct tm localNow;
    const bool clockSynced = cfg.timezoneReady && getLocalTime(&localNow, 2);
    doc["clockSynced"] = clockSynced;
    if (clockSynced) doc["time"] = timeLabel(localNow.tm_hour, localNow.tm_min);
    if (weather.currentReady && isfinite(weather.temperature)) {
      doc["weatherTemperature"] = weather.temperature;
      doc["weatherCondition"] = weatherName(weather.code, weather.usingOWM);
    }
    web.sendHeader("Cache-Control", "no-store");


    doc["screen"] =
      SCREEN_NAMES[screenIndex];

    String json;
    serializeJson(doc, json);

    web.send(
      200,
      "application/json",
      json
    );
  });

  web.on("/generate_204", HTTP_GET, []() {
    web.sendHeader("Location", "/", true);
    web.send(302, "text/plain", "");
  });

  web.on("/hotspot-detect.html", HTTP_GET, []() {
    web.sendHeader("Location", "/", true);
    web.send(302, "text/plain", "");
  });

  web.onNotFound([]() {
    if (setupClientAuthorized()) {
      web.sendHeader(
        "Location",
        "http://192.168.4.1/",
        true
      );

      web.send(302, "text/plain", "");
    } else {
      web.send(404, "text/plain", "Not found");
    }
  });
}

void startWeb() {
  if (webStarted) return;

  web.begin();
  webStarted = true;
}
