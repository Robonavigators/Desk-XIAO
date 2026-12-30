// Desk-XIAO by Robonavigators
// Target: Seeed Studio XIAO ESP32-S3, Arduino-ESP32 3.x.
// See the repository README for wiring, dependencies and setup.
#include "App.h"

// ======================================================
// SETUP
// ======================================================

void setup() {
  Serial.begin(115200);
  thermalNormalMHz = getCpuFrequencyMhz();
  if (thermalNormalMHz != 240 && thermalNormalMHz != 160 && thermalNormalMHz != 80) thermalNormalMHz = 160;

  gpio_deep_sleep_hold_dis();

#if USE_STATUS_LED
  gpio_hold_dis((gpio_num_t)STATUS_LED);
  pinMode(STATUS_LED, OUTPUT);
  digitalWrite(STATUS_LED, HIGH);
#endif

  pinMode(TOUCH_PIN, INPUT_PULLDOWN);

  rawTouchLast =
    digitalRead(TOUCH_PIN) == HIGH;

  stableTouch = rawTouchLast;

  initializeIdentity();
  loadSettings();

  // Clear one-time setup request.
  prefs.begin("deskbuddy", false);
  prefs.putBool("setup", false);
  prefs.end();

  initializeBacklight();
  initializeDisplay();

  dht.begin();
  initializeBuzzer();

  configureRoutes();
  initializeMQTT();

  WiFi.setHostname(
    hostName.c_str()
  );

  setupRequired = setupRequired || (cfg.ssid.isEmpty() && cfg.ssid2.isEmpty()) || forceSetup;
  connectWiFi();
  if (setupRequired) startPortal();

  renderDisplay();

  Serial.println("Desk-XIAO started");
}

// ======================================================
// MAIN LOOP
// ======================================================

void loop() {
  uint32_t now = millis();

  handleTouch();
  updateBuzzer();
  periodicHealthCheck();

  // Deep sleep is intentionally not triggered by TTP223.
  // A sleeping ESP32 cannot execute alarm scheduling.

  // Desk-Companion recovery: retries stay active even with the hotspot running.
  maintainWiFiRecovery();
  const bool connected = WiFi.status() == WL_CONNECTED;
  if (portalActive) dns.processNextRequest();
  if (webStarted) web.handleClient();

  if (connected && !wifiOnline) {
    wifiOnline = true;
    startWeb();
    initializeMDNS();
    initializeOTA();
    configTime(cfg.utcOffset, 0, "pool.ntp.org", "time.google.com");
    requestWeatherRefresh();
    mqttDirty = true;
    Serial.print("Wi-Fi IP: "); Serial.println(WiFi.localIP());
  }
  if (!connected && wifiOnline) {
    wifiOnline = false;
    if (mdnsStarted) { MDNS.end(); mdnsStarted = false; }
  }
  pollWeatherResult();  // Non-blocking, even during Wi-Fi recovery.
  serviceFirmwareUpdate();
  serviceEmotion();
  if (connected) {
    if (otaStarted && !firmwareUpdateBusy()) ArduinoOTA.handle();
    maintainMQTT();
    if (!firmwareUpdateBusy() && activeAlarm < 0 && !toneTestActive &&
        (weatherRefreshRequested || millis() - lastWeather >= WEATHER_INTERVAL))
      refreshWeather();
  }
  if (millis() - lastAlarmPoll >= 200UL) {
    lastAlarmPoll = millis();
    checkAlarms();
  }

  if (
    millis() - lastSensor >= SENSOR_INTERVAL
  ) {
    lastSensor = millis();

    float t = dht.readTemperature();
    float h = dht.readHumidity();

    if (isfinite(t)) roomTemp = t;
    if (isfinite(h)) roomHumidity = h;

    checkThermal();

    mqttDirty = true;
  }

  if (
    mqtt.connected() &&
    (
      mqttDirty ||
      millis() - lastMqttPublish >=
      MQTT_INTERVAL
    )
  ) {
    publishStates();
  }

  serviceScreenCycle();

  // Animate at up to 20 FPS only while the face is visible.
  const bool faceVisible = activeAlarm < 0 && !quickMenuOpen &&
    screenIndex == SCREEN_EYES &&
    !(recoveryAPActive && !recoveryDisplayDismissed &&
      (setupRequired || WiFi.status() != WL_CONNECTED));
  uint32_t interval = faceVisible ? (thermalLevel ? 100UL : 50UL) : 1000UL;

  if (
    lastDraw == 0 ||
    millis() - lastDraw >= interval
  ) {
    lastDraw = millis();
    renderDisplay();
  }

  delay(3);
}
