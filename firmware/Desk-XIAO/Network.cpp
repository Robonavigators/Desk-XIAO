#include "App.h"

// ======================================================
// mDNS
// ======================================================

void initializeMDNS() {
  if (mdnsStarted || !wifiOnline) {
    return;
  }

  if (!MDNS.begin(hostName.c_str())) {
    Serial.println("mDNS failed");
    return;
  }

  MDNS.addService("http", "tcp", 80);

  mdnsStarted = true;

  Serial.println(
    "http://" + hostName + ".local"
  );
}


// Desk-Companion recovery behavior, adapted to Desk-XIAO's TFT and
// its existing password-protected configuration hotspot.
void startPortal() {
  if (portalActive) return;
  WiFi.mode(WIFI_AP_STA); // IMPORTANT: station reconnects continue while AP is up
  WiFi.softAPConfig(IPAddress(192,168,4,1), IPAddress(192,168,4,1),
                    IPAddress(255,255,255,0));
  // Wi-Fi is active, so ESP hardware RNG provides a fresh session key.
  snprintf(apPassword, sizeof(apPassword), "%08lx%08lx",
           (unsigned long)esp_random(), (unsigned long)esp_random());
  if (!WiFi.softAP(apSSID.c_str(), apPassword)) {
    Serial.println("Recovery AP could not start; retrying later");
    return;
  }
  dns.start(53, "*", WiFi.softAPIP());
  portalActive = true;
  portalOpenedAt = millis();
  recoveryAPActive = true;
  recoveryDisplayDismissed = false;
  recoveryTouchDown = false;
  recoveryTapCount = 0;
  lastDraw = 0;
  startWeb();
  Serial.println("Desk-XIAO recovery hotspot: " + apSSID + " http://192.168.4.1/");
  Serial.println("Setup key (also on physical display): " + String(apPassword));
}

void stopRecoveryAP() {
  if (!recoveryAPActive) return;
  dns.stop();
  WiFi.softAPdisconnect(true);
  portalActive = false;
  memset(apPassword, 0, sizeof(apPassword));
  recoveryAPActive = false;
  recoveryDisplayDismissed = false;
  recoveryTouchDown = false;
  recoveryTapCount = 0;
  lastDraw = 0;
  Serial.println("Recovery hotspot closed: Wi-Fi reconnected");
}

void attemptSavedWiFi(bool backup) {
  const String &ssid = backup ? cfg.ssid2 : cfg.ssid;
  const String &pass = backup ? cfg.wifiPassword2 : cfg.wifiPassword;
  if (ssid.isEmpty()) return;
  WiFi.disconnect(false);
  WiFi.begin(ssid.c_str(), pass.c_str());
  wifiStarted = millis();
  lastWifiAttempt = millis();
  wifiAttemptActive = true;
  trySecondaryNext = !backup && !cfg.ssid2.isEmpty();
  Serial.println(String("Wi-Fi trying ") + (backup ? "backup: " : "primary: ") + ssid);
}

void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(false); // alternation managed here; prevents conflicting retries
  wifiOfflineSince = millis();
  if (!cfg.ssid.isEmpty()) attemptSavedWiFi(false);
  else if (!cfg.ssid2.isEmpty()) attemptSavedWiFi(true);
  else startPortal();
}

void maintainWiFiRecovery() {
  const bool connected = WiFi.status() == WL_CONNECTED;
  const uint32_t now = millis();
  if (connected) {
    wifiAttemptActive = false;
    wifiWasConnected = true;
    wifiOfflineSince = 0;
    if (recoveryAPActive) {
      // An explicitly requested configuration session must stay open long enough.
      if (forceSetup && now - portalOpenedAt < MANUAL_SETUP_TIMEOUT_MS) return;
      forceSetup = false;
      if (!recoveryConnectedSince) recoveryConnectedSince = now;
      if (now - recoveryConnectedSince >= SETUP_FINISH_DELAY_MS) {
        if (setupRequired) {
          prefs.begin("deskbuddy", false);
          prefs.putBool("provisioned", true);
          prefs.end();
        }
        setupRequired = false;
        stopRecoveryAP();
      }
    } else recoveryConnectedSince = 0;
  } else {
    recoveryConnectedSince = 0;
    if (wifiWasConnected) {
      wifiWasConnected = false;
      wifiAttemptActive = false;
      lastWifiAttempt = now - WIFI_RETRY_MS;
      trySecondaryNext = false;
    }
    if (!wifiOfflineSince) wifiOfflineSince = now;
    if ((!cfg.ssid.isEmpty() || !cfg.ssid2.isEmpty()) &&
        (!wifiAttemptActive || now - lastWifiAttempt >= WIFI_RETRY_MS)) {
      const bool backup = cfg.ssid.isEmpty() ||
                         (trySecondaryNext && !cfg.ssid2.isEmpty());
      attemptSavedWiFi(backup);
    }
    if (!portalActive && (setupRequired || now - wifiOfflineSince >= WIFI_RECOVERY_DELAY_MS))
      startPortal();
  }
}

void initializeOTA() {
  if (otaStarted) return;

  if (cfg.otaPassword.isEmpty()) {
    return;
  }

  ArduinoOTA.setHostname(
    hostName.c_str()
  );

  ArduinoOTA.setPassword(
    cfg.otaPassword.c_str()
  );

  ArduinoOTA.begin();

  otaStarted = true;
}
