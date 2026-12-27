#include "App.h"

// ======================================================
// PASSIVE BUZZER ENGINE (LEDC PWM; no I2S or background task)
// ======================================================

struct Note {
  uint16_t hz;
  uint16_t ms;
};

const Note arcadeMelody[] = {
  // Original light-footed platformer-style motif.
  {587,110},{740,110},{988,150},{0,70},{880,90},{740,90},
  {659,130},{784,130},{1047,180},{0,80},{988,100},{831,100},
  {784,120},{659,140},{587,260},{0,180}
};
const Note adventureMelody[] = {
  // Original adventure fanfare in a different melodic sequence.
  {440,200},{659,180},{523,160},{784,250},{0,80},{698,140},
  {587,180},{880,320},{0,90},{784,140},{659,160},{698,180},
  {523,200},{587,160},{440,350},{0,180}
};
const Note beepMelody[] = {
  {880, 230}, {0, 120}, {880, 230}, {0, 150}
};
const Note spaceMelody[] = {
  {440, 220}, {554, 200}, {659, 250},
  {0, 80}, {554, 200}, {440, 300}
};

// Four additional original monophonic alert melodies. No audio samples or I2S.
const Note sunriseMelody[] = {
  {392,180},{494,180},{587,180},{784,300},{0,90},{587,150},{659,150},{784,360},{0,250}
};
const Note bellMelody[] = {
  {1047,100},{0,70},{784,100},{0,70},{1047,180},{0,120},{659,280},{0,350}
};
const Note sprintMelody[] = {
  {523,90},{699,90},{587,90},{880,130},{0,60},{784,90},{1047,110},{698,100},{523,260},{0,160}
};
const Note chimeMelody[] = {
  {523,260},{659,260},{784,400},{0,180},{659,220},{587,220},{523,450},{0,350}
};

// A dashboard sound test is temporary and never changes an alarm.
bool toneTestActive = false;
uint8_t toneTestSelection = 2;
uint32_t toneTestStarted = 0;
constexpr uint32_t TONE_TEST_MS = 5000;

size_t buzzerNoteIndex = 0;
uint32_t buzzerNoteStarted = 0;
uint32_t buzzerHandledToken = 0;

void silenceBuzzer() {
  if (buzzerReady) ledcWriteTone(BUZZER_PIN, 0);
}

void stopAlarm() {
  portENTER_CRITICAL(&alarmMux);
  activeAlarm = -1;
  audioToken++;
  portEXIT_CRITICAL(&alarmMux);
  silenceBuzzer();
  mqttDirty = true;
  lastDraw = 0;
}

void startAlarm(int index) {
  if (index < 0 || index >= alarmCount) return;
  toneTestActive = false; // A scheduled alarm always wins over a test.
  quickMenuOpen = false;
  restartConfirmation = false;
  portENTER_CRITICAL(&alarmMux);
  activeAlarm = index;
  playingTone = alarms[index].tone;
  audioToken++;
  portEXIT_CRITICAL(&alarmMux);
  mqttDirty = true;
  lastDraw = 0;
}

void snoozeAlarm() {
  if (activeAlarm < 0) return;
  snoozedAlarm = activeAlarm;
  snoozeDeadline = millis() + 300000UL;
  stopAlarm();
}

void dismissAlarm() {
  snoozedAlarm = -1;
  stopAlarm();
}

void updateBuzzer() {
  if (!buzzerReady) return;
  if (toneTestActive && (activeAlarm >= 0 || millis() - toneTestStarted >= TONE_TEST_MS)) {
    toneTestActive = false;
    audioToken++;
  }
  if (activeAlarm < 0 && !toneTestActive) {
    silenceBuzzer();
    buzzerHandledToken = audioToken;
    buzzerNoteIndex = 0;
    buzzerNoteStarted = 0;
    return;
  }
  const Note* melody = beepMelody;
  size_t count = sizeof(beepMelody) / sizeof(beepMelody[0]);
  switch (activeAlarm >= 0 ? playingTone : toneTestSelection) {
    case 0: melody = arcadeMelody; count = sizeof(arcadeMelody) / sizeof(arcadeMelody[0]); break;
    case 1: melody = adventureMelody; count = sizeof(adventureMelody) / sizeof(adventureMelody[0]); break;
    case 3: melody = spaceMelody; count = sizeof(spaceMelody) / sizeof(spaceMelody[0]); break;
    case 4: melody = sunriseMelody; count = sizeof(sunriseMelody) / sizeof(sunriseMelody[0]); break;
    case 5: melody = bellMelody; count = sizeof(bellMelody) / sizeof(bellMelody[0]); break;
    case 6: melody = sprintMelody; count = sizeof(sprintMelody) / sizeof(sprintMelody[0]); break;
    case 7: melody = chimeMelody; count = sizeof(chimeMelody) / sizeof(chimeMelody[0]); break;
  }
  const uint32_t now = millis();
  if (buzzerHandledToken != audioToken) {
    buzzerHandledToken = audioToken;
    buzzerNoteIndex = 0;
    buzzerNoteStarted = 0;
  }
  if (buzzerNoteStarted == 0 ||
      now - buzzerNoteStarted >= melody[buzzerNoteIndex].ms) {
    if (buzzerNoteStarted != 0) buzzerNoteIndex = (buzzerNoteIndex + 1) % count;
    ledcWriteTone(BUZZER_PIN, melody[buzzerNoteIndex].hz);
    buzzerNoteStarted = now ? now : 1;
  }
}

void initializeBuzzer() {
  buzzerReady = ledcAttach(BUZZER_PIN, 2000, 8);
  if (!buzzerReady) Serial.println("Passive buzzer PWM initialization failed");
  silenceBuzzer();
}

// ======================================================
// ALARM SCHEDULER
// ======================================================

void checkAlarms() {
  if (
    !cfg.alarmsMaster ||
    activeAlarm >= 0
  ) {
    return;
  }

  if (
    snoozedAlarm >= 0 &&
    (int32_t)(millis() - snoozeDeadline) >= 0
  ) {
    int index = snoozedAlarm;

    snoozedAlarm = -1;
    startAlarm(index);
    return;
  }

  struct tm now;

  if (!cfg.timezoneReady || !getLocalTime(&now, 2)) {
    return;
  }

  int dayKey =
    now.tm_year * 400 + now.tm_yday;

  for (int i = 0; i < alarmCount; i++) {
    if (
      alarms[i].enabled &&
      alarms[i].hour == now.tm_hour &&
      alarms[i].minute == now.tm_min &&
      alarms[i].lastDay != dayKey
    ) {
      alarms[i].lastDay = dayKey;

      startAlarm(i);
      break;
    }
  }
}
