#ifndef DESK_XIAO_EMOTIONS_H
#define DESK_XIAO_EMOTIONS_H

#include "State.h"

// Seven-byte vector instructions, stored in flash.
struct FaceCommand {
  uint8_t op, x, y, a, b, c, d;
};
struct EmotionDefinition {
  const char* name;
  uint16_t start;
  uint8_t count, eyeCount, motion, blink;
};

static_assert(sizeof(FaceCommand) == 7, "Face command must stay compact");

const char* emotionName(uint8_t id);
bool selectEmotionMode(int id, bool showScreen = true);
bool setEmotionInterval(uint8_t seconds);
void selectEmotion(uint8_t id);
void serviceEmotion();
void drawEmotionFace(uint8_t id, uint16_t fg, uint16_t bg);

#endif
