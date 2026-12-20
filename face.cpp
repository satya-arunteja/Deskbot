// face.cpp - eye engine: shapes, blending, blinking, glancing, mood effects
#include "deskbot.h"

const char* const MOOD_NAMES[MOOD_COUNT] = { "neutral", "happy", "sad", "sleepy", "angry", "bored" };

const EyeShape MOOD_SHAPES[MOOD_COUNT] = {
  //  w   h   r  dx  dy  top angry sad happy
  { 26, 28,  7,  0,  0,  0,  0,  0,  0 },   // neutral (resting face)
  { 28, 26,  8,  0, -2,  0,  0,  0, 11 },   // happy
  { 24, 22,  6,  0,  5,  0,  0, 10,  0 },   // sad
  { 28, 10,  3,  0,  8,  0,  0,  0,  0 },   // sleepy
  { 26, 24,  4,  0,  0,  0, 12,  0,  0 },   // angry
  { 28, 26,  5,  0,  2, 12,  0,  0,  0 },   // bored
};

Mood mood = NEUTRAL, reactionMood = HAPPY, fxMood = NEUTRAL;
uint32_t reactionUntil = 0;
EyeShape cur = MOOD_SHAPES[NEUTRAL];
float openK = 0.06f, pop = 0, popVel = 0;
uint8_t lastKey = 255;
int shakeX = 0;
float glanceX = 0, glanceY = 0, glanceTX = 0, glanceTY = 0;
uint32_t nextGlance = 0, nextBlink = 0, blinkStart = 0;
bool blinking = false;

float blinkScale(uint32_t now) {
  if (!blinking) return 1.0f;
  float p = clamp01((now - blinkStart) / (float)BLINK_MS);
  return 1.0f - 0.9f * sinf(PI * p);
}

void drawEye(float cx, float cy, const EyeShape& s, float scale, bool leftEye) {
  int w = (int)(s.w * (1.0f + 0.30f * pop));
  int h = max(2, (int)(s.h * (1.0f - 0.20f * pop) * scale));
  int x = (int)(cx - w / 2.0f + s.dx + glanceX) + shakeX;
  int y = (int)(cy - h / 2.0f + s.dy + glanceY);
  int r = (int)s.r;
  r = min(r, w / 2 - 1);
  r = min(r, h / 2 - 1);

  u8g2.setDrawColor(1);
  if (r >= 1) u8g2.drawRBox(x, y, w, h, r);
  else        u8g2.drawBox(x, y, w, h);

  u8g2.setDrawColor(0);
  int top = (int)(s.lidTop * scale);
  if (top > 0) u8g2.drawBox(x, y, w, top);
  int innerX = leftEye ? x + w : x;
  int outerX = leftEye ? x : x + w;
  int angry = (int)(s.lidAngry * scale);
  if (angry > 0) u8g2.drawTriangle(x - 1, y - 1, x + w + 1, y - 1, innerX, y + angry);
  int sad = (int)(s.lidSad * scale);
  if (sad > 0)   u8g2.drawTriangle(x - 1, y - 1, x + w + 1, y - 1, outerX, y + sad);
  int happy = (int)(s.happyCut * scale);
  if (happy > 0) u8g2.drawFilledEllipse(x + w / 2, y + h + 2, w / 2 + 3, happy);
  u8g2.setDrawColor(1);
}

void drawEyes(float scale) {
  drawEye(EYE_LX, EYE_Y, cur, scale, true);
  drawEye(EYE_RX, EYE_Y, cur, scale, false);
}

void drawMoodFx(Mood m, uint32_t now, float lx, float rx, float ey, float hw, float hh) {
  switch (m) {
    case HAPPY: {
      drawBlush((int)lx, (int)(ey + hh + 6));
      drawBlush((int)rx, (int)(ey + hh + 6));
      drawSparkle((int)(lx - hw - 8), (int)(ey - hh - 2), 1 + (int)(3 * fabsf(sinf(now * 0.006f))));
      drawSparkle((int)(rx + hw + 8), (int)(ey - hh + 2), 1 + (int)(3 * fabsf(sinf(now * 0.006f + 1.8f))));
      break;
    }
    case SAD: {
      float p = (now % 1600) / 1600.0f;
      drawTear((int)(lx - hw + 3), (int)(ey + hh - 2 + p * 22));
      drawTear((int)(rx + hw - 3), (int)(ey + hh - 2 + fmodf(p + 0.5f, 1.0f) * 22));
      int off = (now / 120) % 4;
      for (int i = 0; i < 6; i++) {
        int x = 22 + i * 17, len = 4 + (i * 7) % 5;
        for (int y = off; y < len + off; y += 2) u8g2.drawPixel(x, y);
      }
      break;
    }
    case SLEEPY: {
      for (int i = 0; i < 3; i++) {
        float p = fmodf(now / 2400.0f + i / 3.0f, 1.0f);
        int s = 3 + (int)(p * 4);
        drawZ((int)(rx + hw + 2 + p * 8 + sinf(p * 6.28f) * 2), (int)(ey - 4 - p * 30), s);
      }
      break;
    }
    case ANGRY: {
      float k = 1.0f + 0.3f * fmaxf(0, sinf(now * 0.012f));
      drawVein(rx + hw + 6, ey - hh - 2, k);
      break;
    }
    case BORED: {
      int n = (now / 450) % 4;
      for (int i = 0; i < n; i++) {
        int x = (int)(rx + hw + 4 + i * 5), y = (int)(ey - hh - 4);
        if (x + 2 <= 127 && y >= 0) u8g2.drawBox(x, y, 2, 2);
      }
      uint32_t c = now % 4000;
      if (c < 1200) {
        float p = c / 1200.0f;
        int x = (int)(lx - hw - 4 - p * 12), y = (int)(ey + hh - 2 - p * 4);
        int r = (int)(3 - p * 2);
        if (x - 6 >= 0 && y + 4 < 64) { u8g2.drawCircle(x, y, r + 1); u8g2.drawCircle(x - 4, y + 1, r); }
      }
      break;
    }
    default: break;
  }
}

void updateFace(uint32_t now) {
  EyeShape t = sceneTarget(now);

  uint8_t key = (scene == SC_FACE) ? (uint8_t)fxMood : (uint8_t)(10 + scene);
  if (key != lastKey) { popVel = 0.3f; lastKey = key; }
  popVel += -0.25f * pop;
  popVel *= 0.75f;
  pop += popVel;

  const float k = 0.25f;
  cur.w        = approach(cur.w,        t.w,        k);
  cur.h        = approach(cur.h,        t.h,        k);
  cur.r        = approach(cur.r,        t.r,        k);
  cur.dx       = approach(cur.dx,       t.dx,       k);
  cur.dy       = approach(cur.dy,       t.dy,       k);
  cur.lidTop   = approach(cur.lidTop,   t.lidTop,   k);
  cur.lidAngry = approach(cur.lidAngry, t.lidAngry, k);
  cur.lidSad   = approach(cur.lidSad,   t.lidSad,   k);
  cur.happyCut = approach(cur.happyCut, t.happyCut, k);

  if (!sceneGlance && now >= nextGlance) {
    int range = (fxMood == BORED) ? 14 : 8;
    glanceTX = random(-range, range + 1);
    glanceTY = random(-3, 4);
    bool calm = (attention != AT_ACTIVE);
    nextGlance = now + (calm ? random(3000, 9000) : random(1500, 5000));
  }
  glanceX = approach(glanceX, glanceTX, 0.15f);
  glanceY = approach(glanceY, glanceTY, 0.15f);

  if (scene != SC_WAKE) {
    if (!blinking && now >= nextBlink) { blinking = true; blinkStart = now; }
    if (blinking && now - blinkStart > BLINK_MS) {
      blinking = false;
      nextBlink = now + random(2000, 6000);
    }
  }

  shakeX = (scene == SC_FACE && fxMood == ANGRY && sinf(now * 0.012f) > 0.8f) ? (int)random(-1, 2) : 0;
}
