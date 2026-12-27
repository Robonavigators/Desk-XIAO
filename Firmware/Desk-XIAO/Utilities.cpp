#include "App.h"

// ======================================================
// UTILITIES
// ======================================================

String htmlEscape(String value) {
  value.replace("&", "&amp;");
  value.replace("<", "&lt;");
  value.replace(">", "&gt;");
  value.replace("\"", "&quot;");
  value.replace("'", "&#39;");
  return value;
}

String urlEncode(const String& value) {
  const char* hex = "0123456789ABCDEF";

  String output;

  for (size_t i = 0; i < value.length(); i++) {
    uint8_t c = (uint8_t)value[i];

    if (
      isalnum(c) ||
      c == '-' ||
      c == '_' ||
      c == '.'
    ) {
      output += (char)c;
    } else {
      output += '%';
      output += hex[c >> 4];
      output += hex[c & 15];
    }
  }

  return output;
}

bool isValidColor(const String& color) {
  if (color.length() != 7) return false;
  if (color[0] != '#') return false;

  for (int i = 1; i < 7; i++) {
    if (!isxdigit((unsigned char)color[i])) {
      return false;
    }
  }

  return true;
}

String mqttTopic(const String& suffix) {
  return mqttBase + "/" + suffix;
}

String timeLabel(int hour, int minute) {
  int h = cfg.hour24
    ? hour
    : ((hour + 11) % 12 + 1);

  char text[20];

  snprintf(
    text,
    sizeof(text),
    "%02d:%02d",
    h,
    minute
  );

  String result(text);

  if (!cfg.hour24) {
    result += hour >= 12 ? " PM" : " AM";
  }

  return result;
}

uint16_t accent565() {
  unsigned long rgb = strtoul(
    cfg.accent.substring(1).c_str(),
    nullptr,
    16
  );

  return tft.color565(
    (rgb >> 16) & 255,
    (rgb >> 8) & 255,
    rgb & 255
  );
}

void initializeIdentity() {
  uint64_t mac = ESP.getEfuseMac();

  char suffix[5];

  snprintf(
    suffix,
    sizeof(suffix),
    "%04x",
    (unsigned)(mac & 0xFFFF)
  );

  deviceId = String(suffix);

  // Use the last two bytes of the Wi-Fi station MAC in normal display order.
  // Keep the separate legacy deviceId unchanged for existing MQTT identities.
  uint8_t stationMac[6] = {};
  if (esp_read_mac(stationMac, ESP_MAC_WIFI_STA) != ESP_OK) {
    // Fallback to the factory eFuse MAC bytes in display order.
    for (size_t i = 0; i < sizeof(stationMac); ++i) {
      stationMac[i] = (uint8_t)(mac >> (8 * i));
    }
  }
  char apSuffix[5];
  snprintf(apSuffix, sizeof(apSuffix), "%02X%02X",
           (unsigned)stationMac[4], (unsigned)stationMac[5]);
  apSSID = "Desk-XIAO-" + String(apSuffix);
  hostName = "desk-xiao";

  mqttBase = "deskbuddy/" + deviceId;

  Serial.println("Desk-XIAO - Robonavigators");
  Serial.println("AP: " + apSSID);
  Serial.println("Host: " + hostName + ".local");
}
