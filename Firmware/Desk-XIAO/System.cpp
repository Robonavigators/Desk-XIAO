#include "App.h"

// ======================================================
// THERMAL / DEEP SLEEP
// ======================================================

const char* thermalStateText() {
  if (!thermalSensorOK) return "Sensor unavailable";
  if (thermalLevel >= 2) return "High throttling";
  if (thermalLevel == 1) return "Reduced performance";
  return "Normal";
}

void checkThermal() {
  const float reading = temperatureRead();
  thermalLastReadingC = reading;
  if (!isfinite(reading) || reading < -20.0f || reading > 125.0f) {
    thermalSensorOK = false;
    return; // Do not change CPU clock from untrustworthy data.
  }
  thermalSensorOK = true;
  if (!isfinite(thermalSmoothedC)) thermalSmoothedC = reading;
  else thermalSmoothedC = thermalSmoothedC * 0.70f + reading * 0.30f;

  const uint32_t now = millis();
  if (now - thermalLastShift < THERMAL_DWELL_MS) return;

  uint8_t wanted = thermalLevel;
  if (thermalLevel == 0 && thermalSmoothedC >= THERMAL_WARM_C) wanted = 1;
  else if (thermalLevel == 1 && thermalSmoothedC >= THERMAL_HOT_C) wanted = 2;
  else if (thermalLevel == 2 && thermalSmoothedC <= THERMAL_COOL_TO_WARM_C) wanted = 1;
  else if (thermalLevel == 1 && thermalSmoothedC <= THERMAL_COOL_TO_NORMAL_C) wanted = 0;
  if (wanted == thermalLevel) return;

  const uint32_t requestedMhz = wanted == 2 ? 80UL : wanted == 1 ? 160UL : thermalNormalMHz;
  const uint32_t nextMhz = requestedMhz > thermalNormalMHz ? thermalNormalMHz : requestedMhz;
  if (getCpuFrequencyMhz() != nextMhz && !setCpuFrequencyMhz(nextMhz)) {
    Serial.printf("Thermal: could not switch CPU to %lu MHz\\n", (unsigned long)nextMhz);
    return;
  }
  thermalLevel = wanted;
  thermalLastShift = now;
  Serial.printf("Thermal: %s; %.1f C; CPU %lu MHz\\n",
                thermalStateText(), thermalSmoothedC, (unsigned long)getCpuFrequencyMhz());
  // No sleep: software alarms, Wi-Fi recovery and MQTT remain serviced.
}

// Not called by the normal control system: this prototype
// remains for optional future hardware RTC/alarm development.
void deepSleep() {
  stopAlarm();

  uint32_t started = millis();

  // Prevent immediate wake while still touched.
  while (digitalRead(TOUCH_PIN) == HIGH) {
    if (millis() - started > 5000) {
      return;
    }

    delay(10);
  }

  delay(150);

  silenceBuzzer();
  if (displayReady) {
    showDeepSleepScreen();
    delay(1500); // Give the sleep message time to be read before blanking.
    // If the touch sensor was pressed during the message, avoid waking immediately.
    if (digitalRead(TOUCH_PIN) == HIGH) {
      renderDisplay();
      return;
    }
  }

#if USE_BC558_PWM
  applyBrightness(0);
#endif

  tft.writecommand(0x28);

#if USE_STATUS_LED
  digitalWrite(STATUS_LED, HIGH);
  gpio_hold_en((gpio_num_t)STATUS_LED);
  gpio_deep_sleep_hold_en();
#endif

  esp_sleep_enable_ext1_wakeup(
    1ULL << TOUCH_PIN,
    ESP_EXT1_WAKEUP_ANY_HIGH
  );

  esp_deep_sleep_start();
}

// ======================================================
// SERIAL HEALTH DIAGNOSTICS
// ======================================================
// The log intentionally omits Wi-Fi passwords, API keys,
// Home Assistant access tokens and MQTT passwords. Setup key is printed only when AP starts.

void printHealthDiagnostics() {
  Serial.println();
  Serial.println("----- Desk-XIAO Health -----");
  Serial.print("Uptime seconds: ");
  Serial.println(millis() / 1000UL);
  Serial.print("Free heap: ");
  Serial.println(ESP.getFreeHeap());
  Serial.print("Wi-Fi connected: ");
  Serial.println(wifiOnline ? "yes" : "no");
  if (wifiOnline) {
    Serial.print("Wi-Fi RSSI: ");
    Serial.println(WiFi.RSSI());
  }
  Serial.print("MQTT connected: ");
  Serial.println(mqtt.connected() ? "yes" : "no");
  Serial.print("Screen: ");
  Serial.println(SCREEN_NAMES[screenIndex]);
  Serial.print("Alarms configured: ");
  Serial.println(alarmCount);
  Serial.print("Alarm currently ringing: ");
  Serial.println(activeAlarm >= 0 ? "yes" : "no");
  Serial.print("CPU temperature: ");
  if (thermalSensorOK && isfinite(thermalLastReadingC)) Serial.println(thermalLastReadingC, 1);
  else Serial.println("not ready");
  Serial.print("Weather provider: ");
  Serial.println(weather.provider);
  Serial.println("-----------------------------");
}

void periodicHealthCheck() {
  static uint32_t lastReport = 0;
  if (millis() - lastReport < 60000UL) return;
  lastReport = millis();
  printHealthDiagnostics();
}
