// you.cpp - your mood, set from the phone. It changes how the bot behaves around you:
//   busy  : acts ×0.3, idle moments half as often, no attention-seeking
//   tired : acts ×0.5, calmer idle moments, no attention-seeking
//   happy : acts ×1.3, more joyful idle moments
//   low   : acts ×0.8, gentler idle moments (calm, grateful, love), no giggles or mischief
//   none  : normal
// It lasts 4 hours, then goes back to none. Not saved: a restart clears it.
// Command: you busy|tired|happy|low|none
#include "deskbot.h"

static const char* const YOU_NAMES[] = { "none", "busy", "tired", "happy", "low" };
static const uint32_t LASTS_MS = 4UL * 3600UL * 1000UL;
static uint8_t you = UM_NONE;
static uint32_t setAt = 0;

uint8_t userMood() {
  if (you != UM_NONE && millis() - setAt > LASTS_MS) { you = UM_NONE; Serial.println("you: back to none"); }
  return you;
}
const char* userMoodName() { return YOU_NAMES[userMood()]; }
long userMoodMinutesLeft() {
  if (userMood() == UM_NONE) return 0;
  return (long)((LASTS_MS - (millis() - setAt)) / 60000UL);
}

bool setUserMood(const char* m) {
  for (uint8_t i = 0; i < COUNT_OF(YOU_NAMES); i++) {
    if (strcmp(m, YOU_NAMES[i])) continue;
    you = i; setAt = millis();
    lastInteraction = setAt;
    static const ExprId ACK[] = { E_HAPPY, E_FOCUSED, E_CALM, E_JOY, E_LOVE };   // how it answers
    if (!actRunning() && scene == SC_FACE) playReaction(ACK[i], 1800);
    Serial.printf("you: %s%s\n", YOU_NAMES[i], i ? " (for 4 h)" : "");
    return true;
  }
  Serial.println("you: busy | tired | happy | low | none");
  return false;
}

float userActFactor() {
  switch (userMood()) {
    case UM_BUSY:  return 0.3f;
    case UM_TIRED: return 0.5f;
    case UM_HAPPY: return 1.3f;
    case UM_LOW:   return 0.8f;
    default:       return 1.0f;
  }
}

// weight of an idle moment, given your mood
uint8_t userIdleWeight(ExprId e, uint8_t w) {
  switch (userMood()) {
    case UM_HAPPY:
      if (e == E_JOY || e == E_GIGGLE || e == E_WINK || e == E_GRATEFUL) return w * 2;
      break;
    case UM_LOW:
      if (e == E_CALM || e == E_GRATEFUL || e == E_LOVE) return w * 2 + 1;
      if (e == E_GIGGLE || e == E_WINK || e == E_MISCHIEVOUS) return 0;
      break;
    case UM_TIRED:
      if (e == E_CALM) return w * 2;
      if (e == E_GIGGLE || e == E_MISCHIEVOUS) return 0;
      break;
    default: break;
  }
  return w;
}

float userIdleGap() {
  switch (userMood()) {
    case UM_BUSY:  return 2.0f;
    case UM_TIRED: return 1.5f;
    default:       return 1.0f;
  }
}

bool userNoSeek() { uint8_t m = userMood(); return m == UM_BUSY || m == UM_TIRED || m == UM_LOW; }
