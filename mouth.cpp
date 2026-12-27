// mouth.cpp - short mouth + hand moments that add a layer on top of the eyes.
// Only for a few expressions and only for a second or two: the face lifts a little to make room,
// the mouth and a paw play, then everything settles back. The 40 eye expressions are unchanged.
#include "deskbot.h"

enum MouthKind : uint8_t { M_NONE, M_YAWN, M_GIGGLE, M_O, M_THINK, M_LAUGH, M_SAD };
struct Moment { ExprId e; MouthKind k; uint16_t ms; };
static const Moment MOMENTS[] = {
  { E_YAWN,      M_YAWN,   1800 },   // wide yawn, paw covers it
  { E_GIGGLE,    M_GIGGLE, 1400 },   // small smile behind a paw
  { E_SURPRISED, M_O,      1200 },   // "o", paws on the cheeks
  { E_SHOCKED,   M_O,      1200 },
  { E_THINKING,  M_THINK,  1600 },   // flat mouth, paw on the chin
  { E_LAUGH,     M_LAUGH,  1400 },   // open laugh
  { E_SAD,       M_SAD,    1300 },   // small wobbly frown
  { E_CRYING,    M_SAD,    1300 },
};
static const float LIFT = 5;                       // px the face moves up to make room

static MouthKind kind = M_NONE;
static ExprId forExpr = E_COUNT;
static uint32_t t0 = 0, endAt = 0;
static uint32_t lastAt[8] = { 0 };

void mouthOnExpr(ExprId e, uint32_t now) {
  if (faceScale < 0.95f || mode != MODE_FACE) return;
  if (moodActRunning() && e != E_JOY) return;                 // the laptop / mug scenes keep the mouth hidden
  for (uint8_t i = 0; i < COUNT_OF(MOMENTS); i++) {
    if (MOMENTS[i].e != e) continue;
    MouthKind k = MOMENTS[i].k;
    if (lastAt[k] && now - lastAt[k] < 6000) return;          // not the same moment again so soon
    kind = k; forExpr = e; t0 = now; endAt = now + MOMENTS[i].ms; lastAt[k] = now;
    return;
  }
}

static float env(uint32_t now) {                            // 0..1 fade in and out
  if (kind == M_NONE) return 0;
  float in = clamp01((now - t0) / 180.0f);
  float out = now >= endAt ? 0 : clamp01((endAt - now) / 220.0f);
  return fminf(in, out);
}

void mouthTick(uint32_t now) {
  if (kind != M_NONE) {
    if (shownExpr != forExpr && endAt > now + 220) endAt = now + 220;   // face moved on: wrap up
    if (now >= endAt || faceScale < 0.95f) { kind = M_NONE; }
  }
  float e = env(now);
  faceLiftY = -LIFT * e * (2 - e);
}

// ---------------- Drawing helpers ----------------
static void fillEllipse(int cx, int cy, int rx, int ry) {
  if (rx < 1 || ry < 1) { clipSpan(cx - rx, cx + rx, cy); return; }
  for (int j = -ry; j <= ry; j++) {
    int s = (int)(rx * sqrtf(1.0f - (j * j) / (float)(ry * ry)) + 0.5f);
    clipSpan(cx - s, cx + s, cy + j);
  }
}
static void curve(int cx, int cy, int half, float bend) {     // bend > 0: smile, < 0: frown
  for (int dx = -half; dx <= half; dx++) {
    float q = dx / (float)half;
    int y = cy + (int)lroundf(bend * (1 - q * q));
    clipPx(cx + dx, y); clipPx(cx + dx, y + 1);
  }
}
static float sm(float p) { p = clamp01(p); return p * p * (3 - 2 * p); }

void mouthDraw(uint32_t now) {
  if (kind == M_NONE || faceScale < 0.95f) return;
  float e = env(now);
  if (e <= 0.02f) return;
  float p = clamp01((now - t0) / (float)(endAt - t0));
  int mx = (int)lroundf(64 + faceOffX + cur.dx * 0.5f + glanceX * 0.6f);
  int my = (int)lroundf(53 + faceOffY);
  switch (kind) {
    case M_YAWN: {
      float a = powf(sinf(PI * p), 0.7f) * e;
      int ry = 1 + (int)lroundf(7 * a), rx = 3 + (int)lroundf(3 * a);
      fillEllipse(mx, my, rx, ry);
      if (ry >= 3) { u8g2.setDrawColor(0); fillEllipse(mx, my, rx - 1, ry - 1); u8g2.setDrawColor(1); }
      float up = sm((p - 0.30f) / 0.25f) * (1 - sm((p - 0.78f) / 0.2f));   // paw comes up to cover it
      if (up > 0.02f) drawMittenSz(mx + 3, (int)lroundf(72 - (72 - (my + 3)) * up), -1, 13, 14);
      break;
    }
    case M_GIGGLE: {
      curve(mx - 3, my - 1, 5, 2.5f * e);
      int shake = ((now - t0) / 90) % 2;
      float up = sm(p / 0.25f) * (1 - sm((p - 0.8f) / 0.2f));
      if (up > 0.02f) drawMittenSz(mx + 9 + shake, (int)lroundf(72 - (72 - (my + 3)) * up), -1, 12, 13);
      break;
    }
    case M_O: {
      int r = 1 + (int)lroundf(2.5f * e);
      fillDisc(mx, my, r);
      if (r >= 3) { u8g2.setDrawColor(0); fillDisc(mx, my, r - 2); u8g2.setDrawColor(1); }
      float up = sm(p / 0.22f) * (1 - sm((p - 0.8f) / 0.2f));         // paws on the cheeks
      if (up > 0.02f) {
        int y = (int)lroundf(72 - (72 - (my - 3)) * up);
        drawMittenSz(mx - 36, y, 1, 12, 13);
        drawMittenSz(mx + 36, y, -1, 12, 13);
      }
      break;
    }
    case M_THINK: {
      int w = (int)lroundf(4 * e);
      clipLine(mx - 1 - w, my, mx - 1 + w, my - 1);
      clipLine(mx - 1 - w, my + 1, mx - 1 + w, my);
      float up = sm(p / 0.25f) * (1 - sm((p - 0.82f) / 0.18f));        // paw on the chin, tapping
      int tap = ((now - t0) / 350) % 2;
      if (up > 0.02f) drawMittenSz(mx + 12, (int)lroundf(74 - (74 - (my + 6)) * up) - tap, -1, 12, 13);
      break;
    }
    case M_LAUGH: {
      int bounce = (int)lroundf(fabsf(sinf((now - t0) * 0.02f)) * 1.5f);
      int rx = 4 + (int)lroundf(4 * e), ry = 2 + (int)lroundf(4 * e);
      int top = my - 2 + bounce;
      for (int j = 0; j <= ry; j++) {                         // open "D" mouth: flat top, round bottom
        int s = (int)(rx * sqrtf(1.0f - (j * j) / (float)(ry * ry)) + 0.5f);
        clipSpan(mx - s, mx + s, top + j);
      }
      if (ry >= 3) {
        u8g2.setDrawColor(0);
        for (int j = 1; j <= ry - 1; j++) {
          int s = (int)((rx - 1) * sqrtf(1.0f - (j * j) / (float)((ry - 1) * (ry - 1))) + 0.5f) - 1;
          if (s > 0) clipSpan(mx - s, mx + s, top + j);
        }
        u8g2.setDrawColor(1);
      }
      break;
    }
    case M_SAD: {
      int wob = (int)lroundf(sinf((now - t0) * 0.025f) * 0.6f);
      curve(mx + wob, my + 1, 4, -2.2f * e);
      break;
    }
    default: break;
  }
}
