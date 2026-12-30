#include "App.h"
#include "EmotionsData.h"

namespace {
uint32_t emotionStartedAt = 0;
uint32_t lastEmotionChange = 0;

// Integer triangle wave keeps animation independent of frame rate.
int emotionWave(uint32_t t, uint32_t period, int amplitude) {
  const uint32_t half = period / 2;
  uint32_t phase = t % period;
  if (phase > half) phase = period - phase;
  return int(phase * (2 * amplitude) / half) - amplitude;
}

void emotionLine(int x1, int y1, int x2, int y2, int width, uint16_t color) {
  const bool horizontal = abs(x2 - x1) >= abs(y2 - y1);
  for (int i = -(width / 2); i < (width + 1) / 2; ++i) {
    canvas.drawLine(x1 + (horizontal ? 0 : i), y1 + (horizontal ? i : 0),
                    x2 + (horizontal ? 0 : i), y2 + (horizontal ? i : 0), color);
  }
  if (width >= 3) {
    canvas.fillCircle(x1, y1, width / 2, color);
    canvas.fillCircle(x2, y2, width / 2, color);
  }
}

void drawFaceCommand(const FaceCommand& cmd, int dx, int dy, uint16_t fg, uint16_t bg) {
  const uint16_t color = (cmd.op & 8) ? bg : fg;
  const int x = cmd.x + dx, y = cmd.y + dy;
  switch (cmd.op & 7) {
    case 0:
      canvas.fillRoundRect(x, y, cmd.a, cmd.b, cmd.c, color);
      break;
    case 1:
      canvas.fillEllipse(x, y, cmd.a, cmd.b, color);
      break;
    case 2:
      for (int i = 0; i < cmd.c; ++i) {
        canvas.drawEllipse(x, y, cmd.a - i, cmd.b - i, color);
      }
      break;
    case 3:
      emotionLine(x, y, cmd.a + dx, cmd.b + dy, cmd.c, color);
      break;
    case 4:
      canvas.fillTriangle(x, y, cmd.a + dx, cmd.b + dy, cmd.c + dx, cmd.d + dy, color);
      break;
  }
}
}

const char* emotionName(uint8_t id) {
  return EMOTION_DEFINITIONS[id < EMOTION_COUNT ? id : 0].name;
}

// Store only deliberate mode changes, never each randomly chosen face.
bool selectEmotionMode(int id, bool showScreen) {
  if (id < -1 || id >= EMOTION_COUNT || firmwareInstallBusy()) return false;
  if (cfg.emotionMode != id) {
    if (!prefs.begin("deskbuddy", false)) return false;
    const bool saved = prefs.putInt("emotionMode", id) == sizeof(int32_t);
    prefs.end();
    if (!saved) return false;
    cfg.emotionMode = int8_t(id);
  }
  if (id >= 0) robotExpression = uint8_t(id);
  emotionStartedAt = lastEmotionChange = millis();
  lastDraw = 0;
  if (showScreen) chooseScreen(SCREEN_EYES);
  return true;
}

void selectEmotion(uint8_t id) {
  if (id < EMOTION_COUNT && !selectEmotionMode(id, true))
    Serial.println("Could not save emotion mode");
}

bool setEmotionInterval(uint8_t seconds) {
  if (seconds < 1 || seconds > 60 || cfg.emotionMode >= 0 || firmwareInstallBusy()) return false;
  if (cfg.emotionIntervalSeconds != seconds) {
    if (!prefs.begin("deskbuddy", false)) return false;
    const bool saved = prefs.putUInt("emoInterval", seconds) == sizeof(uint32_t);
    prefs.end();
    if (!saved) return false;
    cfg.emotionIntervalSeconds = seconds;
  }
  lastEmotionChange = millis();
  return true;
}

void serviceEmotion() {
  const uint32_t now = millis();
  const bool recoveryVisible = recoveryAPActive && !recoveryDisplayDismissed &&
    (setupRequired || WiFi.status() != WL_CONNECTED);
  // Like Desk-Companion, auto emotions run only on the face screen.
  // Let elapsed time carry across normal screen changes, as in Desk-Companion.
  // Pause during interruptions and never override the screen timer.
  if (cfg.emotionMode >= 0 || !displayReady || displayStartupActive() ||
      activeAlarm >= 0 || quickMenuOpen ||
      recoveryVisible || firmwareInstallBusy()) {
    lastEmotionChange = now;
    return;
  }
  if (screenIndex != SCREEN_EYES ||
      now - lastEmotionChange < uint32_t(cfg.emotionIntervalSeconds) * 1000UL) return;
  uint8_t next = uint8_t(random(0, EMOTION_COUNT - 1));
  if (next >= robotExpression) ++next; // uniform choice, excluding current face
  robotExpression = next;
  emotionStartedAt = lastEmotionChange = now;
  lastDraw = 0;
}

void drawEmotionFace(uint8_t id, uint16_t fg, uint16_t bg) {
  const EmotionDefinition& e = EMOTION_DEFINITIONS[id < EMOTION_COUNT ? id : 0];
  const uint32_t t = millis() - emotionStartedAt;
  int dx = 0, dy = 0;
  switch (e.motion) {
    case 1: dy = emotionWave(t, 760, 3); break;
    case 2: dx = emotionWave(t, 1600, 3); break;
    case 3: dx = emotionWave(t, 280, 2); break;
    case 4: dy = emotionWave(t, 2400, 2); break;
    default: dy = emotionWave(t, 1800, 1); break;
  }
  const bool blink = e.blink && t % 4200UL > 4050UL;
  for (uint8_t i = 0; i < e.count; ++i) {
    if (blink && i < e.eyeCount) continue;
    drawFaceCommand(FACE_COMMANDS[e.start + i], dx, dy, fg, bg);
  }
  if (blink) {
    canvas.fillRoundRect(29 + dx, 42 + dy, 38, 5, 2, fg);
    canvas.fillRoundRect(93 + dx, 42 + dy, 38, 5, 2, fg);
  }
}
