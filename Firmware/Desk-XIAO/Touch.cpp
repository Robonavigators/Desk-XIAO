#include "App.h"

// ======================================================
// TOUCH
// ======================================================

bool rawTouchLast = false;
bool stableTouch = false;
bool holdHandled = false;
uint8_t tapCount = 0;
uint32_t rawChangedAt = 0;
uint32_t pressedAt = 0;
uint32_t releasedAt = 0;
static uint32_t lastScreenActivity = 0;

void chooseScreen(uint8_t next) {
  if (next >= SCREEN_COUNT) next = SCREEN_CLOCK;
  screenIndex = next;
  lastScreenActivity = millis();
  quickMenuOpen = false;
  mqttDirty = true;
  lastDraw = 0;
}

void switchNextScreen() {
  chooseScreen((screenIndex + 1) % SCREEN_COUNT);
}

// Auto mode uses the same screen-selection path as touch and MQTT.
// Restart the interval after interruptions or interaction, never catch up.
void serviceScreenCycle() {
  const uint32_t now = millis();
  const bool recoveryVisible = recoveryAPActive && !recoveryDisplayDismissed &&
    (setupRequired || WiFi.status() != WL_CONNECTED);
  if (!cfg.autoSwitchSeconds || !displayReady || displayStartupActive() ||
      recoveryVisible || quickMenuOpen || activeAlarm >= 0 ||
      firmwareInstallBusy() || rawTouchLast || stableTouch || tapCount) {
    lastScreenActivity = now;
    return;
  }
  if (now - lastScreenActivity >= uint32_t(cfg.autoSwitchSeconds) * 1000UL) {
    switchNextScreen();
  }
}

void showQuickActions() {
  if (activeAlarm >= 0) return;
  quickMenuOpen = !quickMenuOpen;
  restartConfirmation = false;
  quickCursor = 0;
  lastDraw = 0;
}

void scheduleWiFiSetup() {
  if (firmwareInstallBusy()) return;
  prefs.begin("deskbuddy", false);
  prefs.putBool("setup", true);
  prefs.end();
  ESP.restart();
}

void performQuickAction() {
  if (!quickMenuOpen) return;

  switch (quickCursor) {
    case ACTION_WIFI_SETUP:
      scheduleWiFiSetup();
      return;

    case ACTION_REFRESH_WEATHER:
      // Forces a refresh in the normal loop.
      requestWeatherRefresh();
      break;

    case ACTION_ALARMS_MASTER:
      cfg.alarmsMaster = !cfg.alarmsMaster;
      if (!cfg.alarmsMaster) {
        stopAlarm();
        snoozedAlarm = -1;
      }
      saveSettings();
      mqttDirty = true;
      break;

    case ACTION_ROBOT_EYES:
      chooseScreen(SCREEN_EYES);
      return;

    case ACTION_CLOCK:
      chooseScreen(SCREEN_CLOCK);
      return;

    case ACTION_RESTART:
      if (firmwareInstallBusy()) break;
      if (restartConfirmation &&
          (int32_t)(millis() - restartConfirmDeadline) <= 0) {
        ESP.restart();
      }
      restartConfirmation = true;
      restartConfirmDeadline = millis() + 5000UL;
      lastDraw = 0;
      return;

    case ACTION_EXIT:
      break;
  }

  restartConfirmation = false;
  quickMenuOpen = false;
  lastDraw = 0;
}

void singleTap() {
  // Alarm actions take priority over all screen shortcuts.
  if (activeAlarm >= 0) {
    stopAlarm();
    return;
  }

  if (quickMenuOpen) {
    quickCursor = (quickCursor + 1) % QUICK_ACTION_COUNT;
    restartConfirmation = false;
    lastDraw = 0;
    return;
  }

  if (screenIndex == SCREEN_ALARMS && alarmCount > 0) {
    // Navigate saved alarms, then continue to Robot Eyes.
    if (alarmCursor + 1 < alarmCount) {
      alarmCursor++;
      lastDraw = 0;
    } else {
      alarmCursor = 0;
      if (cfg.emotionMode >= 0 && !selectEmotionMode(-1, false))
        Serial.println("Could not save automatic emotion mode");
      chooseScreen(SCREEN_EYES);
    }
    return;
  }

  // A deliberate single tap leaves a fixed face and restores automatic mode,
  // matching Desk-Companion. Automatic screen rotation does not change the mode.
  if (cfg.emotionMode >= 0 && !selectEmotionMode(-1, false))
    Serial.println("Could not save automatic emotion mode");
  switchNextScreen();
}

void doubleTap() {
  if (activeAlarm >= 0) {
    snoozeAlarm();
    return;
  }

  if (quickMenuOpen) {
    performQuickAction();
    return;
  }

  switch (screenIndex) {
    case SCREEN_CLOCK:
      cfg.hour24 = !cfg.hour24;
      saveSettings();
      break;

    case SCREEN_WEATHER:
      requestWeatherRefresh();
      break;

    case SCREEN_FORECAST:
      forecastCursor = (forecastCursor + 1) % 3;
      break;

    case SCREEN_ALARMS:
      if (alarmCount > 0) {
        Alarm& target = alarms[alarmCursor % alarmCount];
        target.enabled = !target.enabled;
        saveSettings();
      }
      break;

    case SCREEN_EYES:
      selectEmotion((robotExpression + 1) % EMOTION_COUNT);
      break;

  }

  lastDraw = 0;
  mqttDirty = true;
}

void tripleTap() {
  if (activeAlarm >= 0) return;
  if (recoveryAPActive && !recoveryDisplayDismissed &&
      (setupRequired || WiFi.status() != WL_CONNECTED)) {
    recoveryDisplayDismissed = true;
    lastDraw = 0;
    return;
  }
  showQuickActions();
}

void longPress() {
  if (activeAlarm < 0 && recoveryAPActive && recoveryDisplayDismissed &&
      (setupRequired || WiFi.status() != WL_CONNECTED)) {
    recoveryDisplayDismissed = false;
    quickMenuOpen = false;
    restartConfirmation = false;
    lastDraw = 0;
  }
}

void dispatchFinishedTapSequence() {
  lastScreenActivity = millis();
  uint8_t count = tapCount;
  tapCount = 0;

  if (recoveryAPActive && !recoveryDisplayDismissed && activeAlarm < 0 &&
      (setupRequired || WiFi.status() != WL_CONNECTED)) {
    if (count >= 3) tripleTap();
    return;
  }
  switch (count) {
    case 1: singleTap(); break;
    case 2: doubleTap(); break;
    default: tripleTap(); break;
  }
}

void handleTouch() {
  uint32_t now = millis();
  bool raw = digitalRead(TOUCH_PIN) == HIGH;

  if (raw != rawTouchLast) {
    rawTouchLast = raw;
    rawChangedAt = now;
  }

  if (raw != stableTouch &&
      now - rawChangedAt >= TOUCH_DEBOUNCE) {
    stableTouch = raw;

    if (raw) {
      pressedAt = now;
      holdHandled = false;
    } else if (!holdHandled) {
      // Triple-tap requires delaying singles and doubles
      // until this sequence is fully classified.
      tapCount = min((int)tapCount + 1, 3);
      releasedAt = now;

      // A third tap completes the gesture immediately.
      if (tapCount == 3) {
        dispatchFinishedTapSequence();
      }
    }
  }

  if (stableTouch && !holdHandled &&
      now - pressedAt >= LONG_PRESS_TIME) {
    holdHandled = true;
    tapCount = 0;
    longPress();
  }

  const uint32_t tapWindow = (recoveryAPActive && !recoveryDisplayDismissed)
    ? 700UL : MULTITAP_WINDOW;
  if (tapCount > 0 && !stableTouch &&
      now - releasedAt > tapWindow) {
    dispatchFinishedTapSequence();
  }
}
