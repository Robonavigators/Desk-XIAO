#include "App.h"

// ======================================================
// HOME ASSISTANT MQTT
// ======================================================

void mqttPublish(
  const String& suffix,
  const String& payload,
  bool retained = true
) {
  if (!mqtt.connected()) return;

  mqtt.publish(
    mqttTopic(suffix).c_str(),
    payload.c_str(),
    retained
  );
}

void publishStates() {
  if (!mqtt.connected()) return;

  if (isfinite(roomTemp)) {
    mqttPublish(
      "temperature/state",
      String(roomTemp, 1)
    );
  }

  if (isfinite(roomHumidity)) {
    mqttPublish(
      "humidity/state",
      String(roomHumidity, 1)
    );
  }

  mqttPublish(
    "screen/state",
    SCREEN_NAMES[screenIndex]
  );



  mqttPublish(
    "alarms/state",
    cfg.alarmsMaster ? "ON" : "OFF"
  );

  mqttPublish(
    "ringing/state",
    activeAlarm >= 0 ? "ON" : "OFF"
  );

#if USE_BC558_PWM
  if (pwmAvailable) {
    JsonDocument doc;

    doc["state"] =
      cfg.brightness > 0 ? "ON" : "OFF";

    doc["brightness"] = cfg.brightness;

    String payload;
    serializeJson(doc, payload);

    mqttPublish(
      "backlight/state",
      payload
    );
  }
#endif

  lastMqttPublish = millis();
  mqttDirty = false;
}

void mqttDiscovery(
  const char* component,
  const char* objectId,
  const char* name,
  const char* stateName,
  const char* commandName = nullptr
) {
  JsonDocument doc;

  String unique =
    "deskbuddy_" + deviceId + "_" + objectId;

  doc["name"] = name;
  doc["unique_id"] = unique;

  doc["state_topic"] =
    mqttTopic(String(stateName) + "/state");

  doc["availability_topic"] =
    mqttTopic("availability");

  if (commandName) {
    doc["command_topic"] =
      mqttTopic(
        String(commandName) + "/set"
      );
  }

  JsonObject device =
    doc["device"].to<JsonObject>();

  device["identifiers"]
    .to<JsonArray>()
    .add("deskbuddy_" + deviceId);

  device["name"] =
    "Desk-XIAO " + deviceId;

  device["manufacturer"] =
    "Robonavigators";

  device["model"] =
    "XIAO ESP32-S3";

  device["sw_version"] =
    "Desk-XIAO Beta";

  device["configuration_url"] =
    "http://" + hostName + ".local/";

  String kind(component);

  if (kind == "sensor") {
    doc["state_class"] = "measurement";

    if (String(objectId) == "temperature") {
      doc["device_class"] = "temperature";
      doc["unit_of_measurement"] = "°C";
    }

    if (String(objectId) == "humidity") {
      doc["device_class"] = "humidity";
      doc["unit_of_measurement"] = "%";
    }
  }

  if (kind == "select") {
    JsonArray options =
      doc["options"].to<JsonArray>();

    for (const char* name : SCREEN_NAMES) {
      options.add(name);
    }
  }

  if (kind == "light") {
    doc["schema"] = "json";

    doc["supported_color_modes"]
      .to<JsonArray>()
      .add("brightness");
  }

  String payload;
  serializeJson(doc, payload);

  String discoveryTopic =
    "homeassistant/" + kind +
    "/" + unique + "/config";

  mqtt.publish(
    discoveryTopic.c_str(),
    payload.c_str(),
    true
  );
}

void publishDiscovery() {
  mqttDiscovery(
    "sensor",
    "temperature",
    "Room Temperature",
    "temperature"
  );

  mqttDiscovery(
    "sensor",
    "humidity",
    "Room Humidity",
    "humidity"
  );

  mqttDiscovery(
    "select",
    "screen",
    "Display Screen",
    "screen",
    "screen"
  );

  mqttDiscovery(
    "switch",
    "alarms",
    "Alarms Enabled",
    "alarms",
    "alarms"
  );

  mqttDiscovery(
    "binary_sensor",
    "ringing",
    "Alarm Ringing",
    "ringing"
  );

  mqtt.publish(("homeassistant/binary_sensor/deskbuddy_" + deviceId + "_homeassistant/config").c_str(), "", true);

#if USE_BC558_PWM
  if (pwmAvailable) {
    mqttDiscovery(
      "light",
      "backlight",
      "TFT Backlight",
      "backlight",
      "backlight"
    );
  }
#else
  // Remove stale retained discovery if PWM
  // was enabled in an earlier firmware.
  String oldTopic =
    "homeassistant/light/deskbuddy_" +
    deviceId + "_backlight/config";

  mqtt.publish(
    oldTopic.c_str(),
    "",
    true
  );
#endif
}

void onMQTTMessage(
  char* rawTopic,
  byte* payload,
  unsigned int length
) {
  if (length > 512) return;

  String receivedTopic(rawTopic);
  String message;

  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }

  message.trim();

  if (
    receivedTopic ==
    mqttTopic("screen/set")
  ) {
    for (int i = 0; i < SCREEN_COUNT; i++) {
      if (message == SCREEN_NAMES[i]) {
        chooseScreen(i);

        lastDraw = 0;
        mqttDirty = true;

        break;
      }
    }
  }

  else if (
    receivedTopic ==
    mqttTopic("alarms/set")
  ) {
    if (message == "ON" || message == "OFF") {
      cfg.alarmsMaster =
        message == "ON";

      if (!cfg.alarmsMaster) {
        stopAlarm();
        snoozedAlarm = -1;
      }

      saveSettings();
      mqttDirty = true;
    }
  }

#if USE_BC558_PWM
  else if (
    receivedTopic ==
    mqttTopic("backlight/set")
  ) {
    JsonDocument doc;

    if (deserializeJson(doc, message)) {
      return;
    }

    String state = doc["state"] | "";

    if (state == "OFF") {
      applyBrightness(0);
    } else if (state == "ON") {
      int brightness =
        doc["brightness"] |
        (int)lastNonzeroBrightness;

      applyBrightness(
        (uint8_t)constrain(
          brightness,
          1,
          255
        )
      );
    }

    saveSettings();
  }
#endif
}

void initializeMQTT() {
  mqtt.setBufferSize(2048);
  mqtt.setKeepAlive(30);
  mqtt.setSocketTimeout(2);

  mqtt.setCallback(onMQTTMessage);

  if (!cfg.mqttHost.isEmpty()) {
    mqtt.setServer(
      cfg.mqttHost.c_str(),
      cfg.mqttPort
    );
  }
}

void maintainMQTT() {
  if (
    !wifiOnline ||
    portalActive ||
    cfg.mqttHost.isEmpty()
  ) {
    return;
  }

  if (mqtt.connected()) {
    mqtt.loop();
    return;
  }

  uint32_t now = millis();

  if (
    lastMqttAttempt != 0 &&
    now - lastMqttAttempt < MQTT_RETRY
  ) {
    return;
  }

  lastMqttAttempt = now;

  String client =
    "DeskBuddy-" + deviceId;

  String availability =
    mqttTopic("availability");

  bool connected = false;

  if (cfg.mqttUser.isEmpty()) {
    connected = mqtt.connect(
      client.c_str(),
      availability.c_str(),
      0,
      true,
      "offline"
    );
  } else {
    connected = mqtt.connect(
      client.c_str(),
      cfg.mqttUser.c_str(),
      cfg.mqttPassword.c_str(),
      availability.c_str(),
      0,
      true,
      "offline"
    );
  }

  if (!connected) return;

  mqttPublish("availability", "online");

  mqtt.subscribe(
    mqttTopic("screen/set").c_str()
  );

  mqtt.subscribe(
    mqttTopic("alarms/set").c_str()
  );

#if USE_BC558_PWM
  if (pwmAvailable) {
    mqtt.subscribe(
      mqttTopic("backlight/set").c_str()
    );
  }
#endif

  publishDiscovery();
  publishStates();

  Serial.println("Home Assistant MQTT connected");
}
