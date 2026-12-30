#include "App.h"

// ======================================================
// NVS SETTINGS
// ======================================================

void loadSettings() {
  prefs.begin("deskbuddy", true);

  cfg.ssid = prefs.getString("ssid", "");
  setupRequired = !prefs.getBool("provisioned", false);

  cfg.wifiPassword =
    prefs.getString("wifi", "");
  cfg.ssid2 = prefs.getString("ssid2", "");
  cfg.wifiPassword2 = prefs.getString("wifi2", "");

  cfg.city =
    prefs.getString("city", cfg.city);
  cfg.region = prefs.getString("region", "");
  cfg.country = prefs.getString("country", "");

  cfg.accent =
    prefs.getString("accent", cfg.accent);

  // OpenWeatherMap key is recovered from NVS.
  cfg.weatherKey =
    prefs.getString("owmkey", "");

  cfg.mqttHost =
    prefs.getString("mhost", "");

  cfg.mqttUser =
    prefs.getString("muser", "");

  cfg.mqttPassword =
    prefs.getString("mpass", "");

  cfg.mqttPort =
    prefs.getUShort("mport", 1883);

  cfg.otaPassword =
    prefs.getString("otapass", "");

  cfg.hour24 =
    prefs.getBool("hour24", true);

  cfg.alarmsMaster =
    prefs.getBool("alarmmaster", true);

  cfg.automaticUpdates = prefs.getBool("autoupdate", true);
  cfg.autoSwitchSeconds = prefs.getUShort("autoswitch", 0);
  if (cfg.autoSwitchSeconds > MAX_AUTO_SWITCH_SECONDS) cfg.autoSwitchSeconds = 0;
  // Preserve an existing manual selection when migrating from older versions.
  const int legacyMode = prefs.isKey("emotion") ? int(prefs.getUChar("emotion", 0)) : -1;
  const int savedMode = prefs.getInt("emotionMode", legacyMode);
  cfg.emotionMode = savedMode >= 0 && savedMode < EMOTION_COUNT ? int8_t(savedMode) : -1;
  robotExpression = cfg.emotionMode < 0 ? 0 : uint8_t(cfg.emotionMode);
  const uint32_t seconds = prefs.getUInt("emoInterval", 5);
  cfg.emotionIntervalSeconds = seconds >= 1 && seconds <= 60 ? uint8_t(seconds) : 5;

  cfg.brightness =
    prefs.getUChar("bright", 180);

  cfg.latitude =
    prefs.getFloat("lat", cfg.latitude);

  cfg.longitude =
    prefs.getFloat("lon", cfg.longitude);

  cfg.utcOffset = prefs.getLong("offset", 0);
  const bool storedLocation = prefs.isKey("city") &&
    prefs.isKey("lat") && prefs.isKey("lon") && prefs.isKey("offset") &&
    !cfg.city.isEmpty() && isfinite(cfg.latitude) && isfinite(cfg.longitude) &&
    cfg.latitude >= -90 && cfg.latitude <= 90 &&
    cfg.longitude >= -180 && cfg.longitude <= 180;
  const bool validOffset = cfg.utcOffset >= -43200 && cfg.utcOffset <= 50400;
  const bool hasTimezoneFlag = prefs.isKey("tzready");
  // Old builds stored the actual offset but had no validity flag. Retain
  // it for the clock/alarms; re-resolve legacy coordinates before fetching.
  // A newer explicit false means the user changed location: never override it.
  cfg.timezoneReady = storedLocation && validOffset &&
    (hasTimezoneFlag ? prefs.getBool("tzready", false) : true);
  geoResolved = cfg.timezoneReady && !cfg.country.isEmpty() &&
    prefs.getBool("geoready", hasTimezoneFlag);
  if (!cfg.timezoneReady) {
    cfg.latitude = NAN;
    cfg.longitude = NAN;
    cfg.utcOffset = 0;
  }

  // The original fixed-slot format predates the provisioning flag.
  uint8_t defaultCount = prefs.isKey("a0") ? 10 : 0;

  alarmCount = min(
    (int)prefs.getUChar("acount", defaultCount),
    10
  );

  for (int i = 0; i < 10; i++) {
    String key = "a" + String(i);

    uint32_t value =
      prefs.getUInt(key.c_str(), 0);

    alarms[i].enabled = value & 1;
    alarms[i].hour = (value >> 1) & 31;
    alarms[i].minute = (value >> 6) & 63;
    alarms[i].tone = (value >> 12) & 7;

    if (
      alarms[i].hour > 23 ||
      alarms[i].minute > 59 ||
      alarms[i].tone >= TONE_COUNT
    ) {
      alarms[i] = Alarm();
    }
  }

  forceSetup =
    prefs.getBool("setup", false);

  prefs.end();

  if (!isValidColor(cfg.accent)) {
    cfg.accent = "#0484f8";
  }

}

void saveSettings() {
  prefs.begin("deskbuddy", false);
  // Remove obsolete bridge credentials from NVS.
  for (const char* key : {"hahost", "hatoken", "haport", "fcount"}) { if (prefs.isKey(key)) prefs.remove(key); }
  for (int i=0;i<8;i++) { String a="fid"+String(i), b="flab"+String(i); if(prefs.isKey(a.c_str())) prefs.remove(a.c_str()); if(prefs.isKey(b.c_str())) prefs.remove(b.c_str()); }


  prefs.putString("ssid", cfg.ssid);
  prefs.putString("wifi", cfg.wifiPassword);
  prefs.putString("ssid2", cfg.ssid2);
  prefs.putString("wifi2", cfg.wifiPassword2);

  prefs.putString("city", cfg.city);
  prefs.putString("region", cfg.region);
  prefs.putString("country", cfg.country);
  prefs.putString("accent", cfg.accent);

  // Persistent weather API key.
  prefs.putString("owmkey", cfg.weatherKey);

  prefs.putString("mhost", cfg.mqttHost);
  prefs.putString("muser", cfg.mqttUser);
  prefs.putString("mpass", cfg.mqttPassword);
  prefs.putUShort("mport", cfg.mqttPort);

  prefs.putString("otapass", cfg.otaPassword);

  prefs.putBool("hour24", cfg.hour24);
  prefs.putUShort("autoswitch", cfg.autoSwitchSeconds);

  prefs.putBool(
    "alarmmaster",
    cfg.alarmsMaster
  );

  prefs.putUChar("bright", cfg.brightness);

  prefs.putFloat("lat", cfg.latitude);
  prefs.putFloat("lon", cfg.longitude);
  prefs.putLong("offset", cfg.utcOffset);
  prefs.putBool("tzready", cfg.timezoneReady);
  prefs.putBool("geoready", geoResolved);

  // Real number of created alarms.
  prefs.putUChar("acount", alarmCount);

  for (int i = 0; i < 10; i++) {
    uint32_t value = 0;

    if (i < alarmCount) {
      value =
        (alarms[i].enabled ? 1UL : 0UL) |
        ((uint32_t)alarms[i].hour << 1) |
        ((uint32_t)alarms[i].minute << 6) |
        ((uint32_t)alarms[i].tone << 12);
    }

    prefs.putUInt(
      ("a" + String(i)).c_str(),
      value
    );
  }

  prefs.end();
}

// Save only the update preference; no reboot or unrelated settings writes.
bool saveAutomaticUpdates(bool enabled) {
  if (!prefs.begin("deskbuddy", false)) return false;
  bool saved = prefs.putBool("autoupdate", enabled) == 1;
  prefs.end();
  if (saved) cfg.automaticUpdates = enabled;
  return saved;
}

void saveLocation() {
  // Avoid writing every setting after
  // each weather refresh.
  prefs.begin("deskbuddy", false);

  prefs.putFloat("lat", cfg.latitude);
  prefs.putFloat("lon", cfg.longitude);
  prefs.putLong("offset", cfg.utcOffset);
  prefs.putBool("tzready", cfg.timezoneReady);
  prefs.putBool("geoready", geoResolved);

  prefs.end();
}
