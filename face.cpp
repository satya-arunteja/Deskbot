// face.cpp - expression engine: 40 expressions as data, drawing styles, effects,
//            animation styles, variants (never the same twice), idle life.
#include "deskbot.h"

const char* const MOOD_NAMES[MOOD_COUNT] = { "neutral", "happy", "sad", "sleepy", "angry", "bored" };

// ---------------------------------------------------------------------------
// Expression library. One row per expression - edit numbers here to tune a face.
// shape: { w, h, r, dx, dy, lidTop, lidAngry, lidSad, happyCut, lidBot, asym }
// ---------------------------------------------------------------------------
const Expression EXPRS[E_COUNT] = {
  // name           family   shape                                         style         fx                          fxOpt                     anim        big  day
  { "neutral",     NEUTRAL, { 26, 28, 7,  0,  0,  0,  0,  0,  0, 0, 0    }, ST_ROUND,     0,                          0,                        AN_NONE,    false, 0 },
  { "calm",        NEUTRAL, { 26, 22, 8,  0,  2,  4,  0,  0,  0, 0, 0    }, ST_ROUND,     0,                          FX_NOTE,                  AN_FLOAT,   false, 0 },
  { "curious",     NEUTRAL, { 26, 28, 7,  4, -2,  0,  0,  0,  0, 0, 0.25f}, ST_ROUND,     0,                          FX_QUESTION,              AN_NONE,    false, 0 },
  { "skeptical",   NEUTRAL, { 26, 24, 6,  0,  0,  0,  4,  0,  0, 0, 0.40f}, ST_ROUND,     0,                          0,                        AN_NONE,    false, 0 },
  { "focused",     NEUTRAL, { 28, 14, 4,  0,  0,  0,  3,  0,  0, 0, 0    }, ST_ROUND,     0,                          0,                        AN_NONE,    false, 0 },
  { "thinking",    NEUTRAL, { 24, 26, 7, -8, -6,  0,  0,  0,  0, 0, 0    }, ST_ROUND,     FX_DOTS,                    0,                        AN_FLOAT,   false, 0 },

  { "happy",       HAPPY,   { 28, 26, 8,  0, -2,  0,  0,  0, 11, 0, 0    }, ST_ROUND,     FX_BLUSH | FX_SPARKLE,      0,                        AN_NONE,    false, 0 },
  { "joy",         HAPPY,   { 28, 14, 0,  0, -2,  0,  0,  0,  0, 0, 0    }, ST_ARC_HAPPY, FX_BLUSH,                   FX_SPARKLE,               AN_BOUNCE,  false, 0 },
  { "laugh",       HAPPY,   { 30, 14, 0,  0, -2,  0,  0,  0,  0, 0, 0    }, ST_ARC_HAPPY, FX_BLUSH,                   FX_SPARKLE,               AN_BOUNCE,  true,  0 },
  { "love",        HAPPY,   { 26, 24, 0,  0, -1,  0,  0,  0,  0, 0, 0    }, ST_HEART,     FX_HEARTS,                  FX_BLUSH,                 AN_PULSE,   false, 3 },
  { "excited",     HAPPY,   { 26, 26, 0,  0, -2,  0,  0,  0,  0, 0, 0    }, ST_STAR,      FX_SPARKLE,                 FX_BLUSH,                 AN_BOUNCE,  true,  1 },
  { "proud",       HAPPY,   { 28, 24, 8,  0, -2, 10,  0,  0, 10, 0, 0    }, ST_ROUND,     0,                          FX_SPARKLE,               AN_NONE,    false, 0 },
  { "giggle",      HAPPY,   { 24, 18, 0,  0,  0,  0,  0,  0,  0, 0, 0    }, ST_SQUEEZE,   FX_BLUSH,                   0,                        AN_SHAKE,   false, 0 },
  { "wink",        HAPPY,   { 26, 28, 7,  0, -1,  0,  0,  0,  0, 0, 0    }, ST_WINK,      0,                          FX_SPARKLE,               AN_NONE,    false, 0 },
  { "grateful",    HAPPY,   { 26, 12, 0,  0, -1,  0,  0,  0,  0, 0, 0    }, ST_ARC_HAPPY, FX_SPARKLE | FX_BLUSH,      0,                        AN_FLOAT,   false, 0 },

  { "sad",         SAD,     { 24, 22, 6,  0,  5,  0,  0, 10,  0, 0, 0    }, ST_ROUND,     FX_TEARS | FX_GLOOM,        0,                        AN_NONE,    false, 0 },
  { "crying",      SAD,     { 24, 18, 6,  0,  6,  0,  0, 11,  0, 0, 0    }, ST_ROUND,     FX_STREAM,                  FX_GLOOM,                 AN_TREMBLE, false, 0 },
  { "lonely",      SAD,     { 18, 18, 6,  0,  8,  0,  0,  6,  0, 0, 0    }, ST_ROUND,     0,                          FX_GLOOM,                 AN_FLOAT,   false, 0 },
  { "pout",        SAD,     { 26, 20, 6,  0,  2,  0,  0,  8,  0, 4, 0    }, ST_ROUND,     0,                          FX_PUFF,                  AN_NONE,    false, 0 },
  { "hurt",        SAD,     { 22, 16, 0,  0,  2,  0,  0,  0,  0, 0, 0    }, ST_SQUEEZE,   FX_TEARS,                   0,                        AN_TREMBLE, false, 0 },

  { "sleepy",      SLEEPY,  { 28, 10, 3,  0,  8,  0,  0,  0,  0, 0, 0    }, ST_ROUND,     FX_ZZZ,                     0,                        AN_NONE,    false, 0 },
  { "drowsy",      SLEEPY,  { 28, 20, 6,  0,  6,  9,  0,  0,  0, 0, 0    }, ST_ROUND,     0,                          FX_ZZZ,                   AN_WIGGLE,  false, 0 },
  { "yawn",        SLEEPY,  { 22, 20, 0,  0,  2,  0,  0,  0,  0, 0, 0    }, ST_SQUEEZE,   0,                          FX_TEARS,                 AN_PULSE,   false, 0 },
  { "dozing",      SLEEPY,  { 26,  3, 0,  0,  6,  0,  0,  0,  0, 0, 0    }, ST_LINE,      FX_ZZZ,                     0,                        AN_FLOAT,   false, 0 },
  { "sleeping",    SLEEPY,  { 26, 10, 0,  0,  6,  0,  0,  0,  0, 0, 0    }, ST_ARC_SLEEP, FX_BUBBLE,                  FX_ZZZ,                   AN_FLOAT,   false, 0 },

  { "angry",       ANGRY,   { 26, 24, 4,  0,  0,  0, 12,  0,  0, 0, 0    }, ST_ROUND,     FX_VEIN,                    0,                        AN_NONE,    false, 0 },
  { "annoyed",     ANGRY,   { 28, 20, 4,  0,  0,  5, 10,  0,  0, 3, 0    }, ST_ROUND,     0,                          FX_VEIN,                  AN_NONE,    false, 0 },
  { "furious",     ANGRY,   { 28, 22, 3,  0,  0,  0, 15,  0,  0, 0, 0    }, ST_ROUND,     FX_VEIN | FX_STEAM,         0,                        AN_SHAKE,   true,  0 },
  { "grumpy",      ANGRY,   { 26, 18, 4, 10,  2,  4,  8,  0,  0, 0, 0    }, ST_ROUND,     0,                          FX_PUFF,                  AN_NONE,    false, 0 },

  { "bored",       BORED,   { 28, 26, 5,  0,  2, 12,  0,  0,  0, 0, 0    }, ST_ROUND,     FX_DOTS | FX_PUFF,          0,                        AN_NONE,    false, 0 },
  { "unimpressed", BORED,   { 28, 24, 4,  0,  0, 13,  0,  0,  0, 6, 0    }, ST_ROUND,     0,                          0,                        AN_NONE,    false, 0 },
  { "sigh",        BORED,   { 28, 22, 6,  0,  4, 10,  0,  4,  0, 0, 0    }, ST_ROUND,     FX_PUFF,                    0,                        AN_NONE,    false, 0 },
  { "restless",    BORED,   { 24, 26, 7,  0,  0,  0,  0,  0,  0, 0, 0    }, ST_ROUND,     0,                          0,                        AN_DART,    false, 0 },

  { "surprised",   NEUTRAL, { 28, 30, 0,  0, -2,  0,  0,  0,  0, 0, 0    }, ST_RING,      0,                          FX_EXCLAIM,               AN_NONE,    true,  0 },
  { "shocked",     NEUTRAL, { 10, 10, 0,  0,  0,  0,  0,  0,  0, 0, 0    }, ST_DOT,       FX_EXCLAIM,                 0,                        AN_TREMBLE, true,  0 },
  { "scared",      SAD,     { 20, 24, 8,  0,  2,  0,  0,  6,  0, 0, 0    }, ST_ROUND,     FX_SWEAT,                   0,                        AN_TREMBLE, false, 0 },
  { "confused",    NEUTRAL, { 24, 26, 7,  0,  0,  0,  0,  0,  0, 0, 0.40f}, ST_ROUND,     FX_QUESTION,                0,                        AN_WIGGLE,  false, 0 },
  { "dizzy",       NEUTRAL, { 24, 24, 0,  0,  0,  0,  0,  0,  0, 0, 0    }, ST_SPIRAL,    0,                          FX_SWEAT,                 AN_WIGGLE,  false, 2 },
  { "embarrassed", HAPPY,   { 22, 14, 0,  0,  2,  0,  0,  0,  0, 0, 0    }, ST_SQUEEZE,   FX_BLUSH | FX_SWEAT,        0,                        AN_TREMBLE, false, 0 },
  { "mischievous", HAPPY,   { 28, 18, 5,  0,  0,  0,  8,  0,  7, 0, 0    }, ST_ROUND,     0,                          FX_SPARKLE,               AN_NONE,    false, 5 },
};

// Resting expression for each mood
const ExprId MOOD_BASE[MOOD_COUNT] = { E_NEUTRAL, E_HAPPY, E_SAD, E_SLEEPY, E_ANGRY, E_BORED };

// ---------------- State ----------------
Mood mood = NEUTRAL;
ExprId shownExpr = E_NEUTRAL;
uint16_t shownFx = 0;
uint32_t reactionUntil = 0;
EyeShape cur = EXPRS[E_NEUTRAL].shape;
float openK = 0.06f, pop = 0, popVel = 0;
uint8_t lastKey = 255;
int shakeX = 0;
float glanceX = 0, glanceY = 0, glanceTX = 0, glanceTY = 0;
static float glanceVX = 0, glanceVY = 0;
uint32_t nextGlance = 0, nextBlink = 0, blinkStart = 0;
bool blinking = false;

static ExprId reactionExpr = E_HAPPY;
static ExprId idleExpr = E_NEUTRAL;
static uint32_t idleUntil = 0, nextIdle = 0;
static ExprId lastPicked = E_COUNT;

// variant of the expression currently shown
static ExprId variantOf = E_COUNT;
static float vJitter = 0, vLookX = 0, vLookY = 0, vIntensity = 1;
static bool vMirror = false;
static uint16_t vFx = 0;

// drawing style switches at the closed point of a blink
static EyeStyle shownStyle = ST_ROUND, pendingStyle = ST_ROUND;
static uint32_t styleSwitchAt = 0;
static AnimStyle shownAnim = AN_NONE;

// burn-in protection: the whole face drifts 0-2 px every 2 minutes
static int orbitX = 0, orbitY = 0;
static uint32_t nextOrbit = 0;

// slideshow for reviewing all expressions ("expr all")
static bool slideshow = false;
static uint8_t slideIdx = 0;
static uint32_t slideNext = 0;

// ---------------- Library helpers ----------------
bool exprUnlocked(ExprId e) {
  return EXPRS[e].unlockDay <= daysTogether;
}

int findExpr(const char* name) {
  for (int i = 0; i < E_COUNT; i++) if (!strcmp(EXPRS[i].name, name)) return i;
  int n = atoi(name);
  if (n > 0 && n <= E_COUNT) return n - 1;       // 1-based numbers
  return -1;
}

void listExprs() {
  for (int i = 0; i < E_COUNT; i++)
    Serial.printf("  %2d %-12s (%s)%s\n", i + 1, EXPRS[i].name, MOOD_NAMES[EXPRS[i].family],
                  exprUnlocked((ExprId)i) ? "" : "  [locked]");
}

// Weighted random pick from a list: skips locked ones, never repeats the last pick,
// and favours expressions you responded to before (brain memory).
ExprId pickExpr(const ExprId* list, uint8_t n) {
  ExprId options[16];
  uint16_t weights[16];
  uint8_t k = 0;
  uint16_t total = 0;
  for (uint8_t i = 0; i < n && k < 16; i++)
    if (exprUnlocked(list[i]) && (list[i] != lastPicked || n == 1)) {
      options[k] = list[i];
      weights[k] = likeWeight(list[i]);
      total += weights[k++];
    }
  if (k == 0) return list[0];
  int r = random(total);
  for (uint8_t i = 0; i < k; i++) if ((r -= weights[i]) < 0) { lastPicked = options[i]; break; }
  return lastPicked;
}

void playReaction(ExprId e, uint32_t ms) {
  reactionExpr = e;
  reactionUntil = millis() + ms;
  variantOf = E_COUNT;                     // force a fresh variant even for the same face
  brainNoteShown(e);
}

void startSlideshow() { slideshow = true; slideIdx = 0; slideNext = 0; }
void stopSlideshow()  { slideshow = false; }

// ---------------- Variants ----------------
static void newVariant(ExprId e) {
  variantOf  = e;
  vJitter    = random(-6, 7) / 100.0f;         // +-6 % size
  vLookX     = random(-5, 6);
  vLookY     = random(-2, 3);
  vMirror    = random(2);
  vIntensity = random(60, 131) / 100.0f;
  vFx        = EXPRS[e].fx;
  for (int b = 0; b < 16; b++)
    if ((EXPRS[e].fxOpt & (1 << b)) && random(2)) vFx |= (1 << b);
}

// ---------------- Idle life (small behaviours while you are around) ----------------
struct IdleAct { ExprId e; uint16_t ms; uint8_t moods; uint8_t weight; };
#define M(x) (1 << (x))
static const IdleAct IDLE_ACTS[] = {
  { E_RESTLESS, 1500, M(NEUTRAL) | M(BORED) | M(HAPPY),  4 },   // look around
  { E_YAWN,     2200, M(NEUTRAL) | M(SLEEPY) | M(BORED),  2 },
  { E_DROWSY,   3000, M(SLEEPY),                          4 },
  { E_WINK,      900, M(HAPPY) | M(NEUTRAL),              2 },
  { E_GIGGLE,   1200, M(HAPPY),                           3 },
  { E_CURIOUS,  2000, M(NEUTRAL) | M(HAPPY),              3 },
  { E_CALM,     3000, M(NEUTRAL) | M(HAPPY),              3 },   // hums sometimes
  { E_SIGH,     2000, M(BORED) | M(SAD),                  3 },
  { E_THINKING, 2500, M(NEUTRAL) | M(BORED),              2 },
  { E_GRATEFUL, 2000, M(HAPPY),                           2 },
  { E_POUT,     2000, M(SAD) | M(ANGRY),                  2 },
  { E_GRUMPY,   2200, M(ANGRY),                           3 },
  { E_LONELY,   2500, M(SAD),                             3 },
};
#undef M

static void updateIdleLife(uint32_t now) {
  if (now < nextIdle || now < reactionUntil) return;
  if (nextIdle == 0) { nextIdle = now + random(8000, 20000); return; }
  uint8_t moodBit = 1 << mood;
  int total = 0;
  for (auto& a : IDLE_ACTS) if ((a.moods & moodBit) && exprUnlocked(a.e)) total += userIdleWeight(a.e, a.weight);
  if (total > 0) {
    int r = random(total);
    for (auto& a : IDLE_ACTS) {
      if (!(a.moods & moodBit) || !exprUnlocked(a.e)) continue;
      if ((r -= userIdleWeight(a.e, a.weight)) < 0) {
        idleExpr = a.e;
        idleUntil = now + a.ms + random(-300, 400);
        variantOf = E_COUNT;
        brainNoteShown(a.e);
        break;
      }
    }
  }
  nextIdle = now + (uint32_t)((inQuiet() ? random(20000, 45000) : random(8000, 20000)) * userIdleGap());
}

// ---------------- Which expression the face shows (SC_FACE only) ----------------
EyeShape faceTarget(uint32_t now) {
  ExprId want;
  uint16_t actFx = 0;
  if (slideshow) {
    if (now >= slideNext) {
      if (slideNext) slideIdx++;
      if (slideIdx >= E_COUNT) { slideshow = false; slideIdx = 0; }
      else Serial.printf("expr %d: %s\n", slideIdx + 1, EXPRS[slideIdx].name);
      slideNext = now + 2500;
      variantOf = E_COUNT;
    }
    want = slideshow ? (ExprId)slideIdx : MOOD_BASE[mood];
  }
  else if (actRunning() && actFace(now, want, actFx)) {
    shownExpr = want; shownFx = actFx; shownAnim = AN_NONE;
    sceneGlance = true;                                // the act decides where the eyes look
    return EXPRS[want].shape;
  }
  else if (attention == AT_NIGHT)       want = E_SLEEPY;
  else if (routineDozing())             want = E_DOZING;     // you're usually away now: it dozes
  else if (now < seekUntil)             want = seekExpr;
  else if (attention != AT_ACTIVE)      want = E_CALM;
  else if (now < reactionUntil)         want = reactionExpr;
  else if (now < idleUntil)             want = idleExpr;
  else                                  want = MOOD_BASE[mood];

  if (attention == AT_ACTIVE && !slideshow) updateIdleLife(now);

  if (want != variantOf) newVariant(want);
  shownExpr = want;
  shownFx   = vFx;
  shownAnim = EXPRS[want].anim;

  EyeShape e = EXPRS[want].shape;
  e.w *= 1 + vJitter;
  e.h *= 1 + vJitter;
  if (vMirror) e.asym = -e.asym;
  if (want != E_THINKING && want != E_GRUMPY) { e.dx += vLookX * 0.3f; e.dy += vLookY * 0.3f; }
  return e;
}

// ---------------- Drawing: eye styles ----------------
float blinkScale(uint32_t now) {
  if (!blinking) return 1.0f;
  float p = clamp01((now - blinkStart) / (float)BLINK_MS);
  return 1.0f - 0.9f * sinf(PI * p);
}

static void thickLine(int x0, int y0, int x1, int y1) {
  for (int o = -1; o <= 1; o++) { u8g2.drawLine(x0, y0 + o, x1, y1 + o); u8g2.drawLine(x0 + o, y0, x1 + o, y1); }
}

static void drawRoundEye(int cx, int cy, int w, int h, const EyeShape& s, float scale, bool leftEye) {
  int x = cx - w / 2, y = cy - h / 2;
  int r = (int)s.r;
  r = min(r, w / 2 - 1);
  r = min(r, h / 2 - 1);
  u8g2.setDrawColor(1);
  if (r >= 1) u8g2.drawRBox(x, y, w, h, r);
  else        u8g2.drawBox(x, y, w, h);

  u8g2.setDrawColor(0);
  int top = (int)(s.lidTop * scale);
  if (top > 0) u8g2.drawBox(x, y, w, top);
  int bot = (int)(s.lidBot * scale);
  if (bot > 0) u8g2.drawBox(x, y + h - bot, w, bot);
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

static void drawHeart(int cx, int cy, int size) {
  int r = max(2, size / 4);
  u8g2.drawDisc(cx - r, cy - r / 2, r);
  u8g2.drawDisc(cx + r, cy - r / 2, r);
  u8g2.drawTriangle(cx - 2 * r, cy - r / 4, cx + 2 * r, cy - r / 4, cx, cy + (int)(1.7f * r));
}

static void drawStarEye(int cx, int cy, int R) {
  int r = max(1, R * 35 / 100);
  int px[8] = { cx, cx + r, cx + R, cx + r, cx, cx - r, cx - R, cx - r };
  int py[8] = { cy - R, cy - r, cy, cy + r, cy + R, cy + r, cy, cy - r };
  for (int i = 0; i < 8; i++) u8g2.drawTriangle(cx, cy, px[i], py[i], px[(i + 1) % 8], py[(i + 1) % 8]);
}

static void drawSpiral(int cx, int cy, int R, float rot) {
  for (float a = 0; a < 3 * TWO_PI; a += 0.15f) {
    float rr = 1 + (R - 1) * a / (3 * TWO_PI);
    int x = cx + (int)(rr * cosf(a + rot)), y = cy + (int)(rr * sinf(a + rot));
    if (x >= 1 && x < 127 && y >= 1 && y < 63) { u8g2.drawPixel(x, y); u8g2.drawPixel(x + 1, y); }
  }
}

static void drawStyledEye(EyeStyle st, int cx, int cy, int w, int h, const EyeShape& s, float scale,
                          bool leftEye, uint32_t now) {
  int hs = max(2, (int)(h * scale));
  switch (st) {
    case ST_ROUND:
      drawRoundEye(cx, cy, w, hs, s, scale, leftEye);
      break;
    case ST_ARC_HAPPY: {                          // ^ ^
      int ry = max(4, h);
      u8g2.drawFilledEllipse(cx, cy + ry / 2, w / 2, ry);
      u8g2.setDrawColor(0);
      u8g2.drawFilledEllipse(cx, cy + ry / 2 + 5, w / 2 + 2, ry);
      u8g2.setDrawColor(1);
      break;
    }
    case ST_ARC_SLEEP: {                          // closed, curved down
      int ry = max(4, h);
      u8g2.drawFilledEllipse(cx, cy - ry / 2, w / 2, ry);
      u8g2.setDrawColor(0);
      u8g2.drawFilledEllipse(cx, cy - ry / 2 - 5, w / 2 + 2, ry);
      u8g2.setDrawColor(1);
      break;
    }
    case ST_LINE:
      u8g2.drawBox(cx - w / 2, cy - 1, w, 3);
      break;
    case ST_SQUEEZE: {                            // > <  (points toward the nose)
      int hw = w * 35 / 100, hh = max(3, hs / 2);
      int tip = leftEye ? cx + hw : cx - hw, back = leftEye ? cx - hw : cx + hw;
      thickLine(back, cy - hh, tip, cy);
      thickLine(tip, cy, back, cy + hh);
      break;
    }
    case ST_HEART:
      drawHeart(cx, cy, (int)(w * (scale < 0.5f ? 0.5f : 1.0f)));
      break;
    case ST_STAR:
      drawStarEye(cx, cy, max(3, min(w, hs) / 2));
      break;
    case ST_X: {
      int d = min(w, h) * 35 / 100;
      thickLine(cx - d, cy - d, cx + d, cy + d);
      thickLine(cx - d, cy + d, cx + d, cy - d);
      break;
    }
    case ST_SPIRAL:
      drawSpiral(cx, cy, min(w, h) / 2, now * (leftEye ? 0.008f : -0.008f));
      break;
    case ST_RING: {                               // o o
      int rx = w / 2, ry = max(3, hs / 2);
      for (int t = 0; t < 3; t++) u8g2.drawEllipse(cx, cy, max(1, rx - t), max(1, ry - t));
      if (ry > 5) u8g2.drawDisc(cx, cy, 3);
      break;
    }
    case ST_DOT:
      u8g2.drawDisc(cx, cy, max(2, min(w, hs) / 2));
      break;
    default:
      drawRoundEye(cx, cy, w, hs, s, scale, leftEye);
      break;
  }
}

// Both eyes, with the expression's motion layered on top
static float eyeOpenL = 1, eyeOpenR = 1;   // current per-eye opening (see oneEyePeek)

void drawEyes(float scale, uint32_t now) {
  float k = (scene == SC_FACE) ? vIntensity : 1.0f;
  AnimStyle an = (scene == SC_FACE) ? shownAnim : AN_NONE;
  float ax = 0, ay = 0, wobL = 1, wobR = 1, pul = 1;
  switch (an) {
    case AN_SHAKE:   ax = sinf(now * 0.09f) * 2 * k; break;
    case AN_BOUNCE:  ay = -fabsf(sinf(now * 0.012f)) * 4 * k; break;
    case AN_WIGGLE:  wobL = 1 + 0.15f * sinf(now * 0.006f); wobR = 2 - wobL; break;
    case AN_PULSE:   pul = 1 + 0.08f * sinf(now * 0.008f) * k; break;
    case AN_FLOAT:   ay = sinf(now * 0.002f) * 2; break;
    case AN_TREMBLE: ax = random(-1, 2); ay = random(-1, 2); break;
    default: break;
  }
  // faceScale shrinks the whole face toward the screen centre (2.5D depth, used by acts)
  const float fs = faceScale;
  EyeShape s = cur;
  if (fs != 1.0f) {
    s.w *= fs; s.h *= fs; s.r *= fs; s.lidTop *= fs; s.lidAngry *= fs; s.lidSad *= fs;
    s.happyCut *= fs; s.lidBot *= fs;
  }
  int w = (int)(s.w * (1.0f + 0.30f * pop) * pul);
  int h = (int)(s.h * (1.0f - 0.20f * pop) * pul);
  float aL = 1 - s.asym, aR = 1 + s.asym;          // one eye bigger
  int cy = (int)(EYE_Y + (cur.dy + glanceY + ay) * fs + faceOffY + faceLiftY) + orbitY;
  int cxL = (int)(64 + (EYE_LX - 64 + cur.dx + glanceX + ax) * fs + faceOffX) + shakeX + orbitX;
  int cxR = (int)(64 + (EYE_RX - 64 + cur.dx + glanceX + ax) * fs + faceOffX) + shakeX + orbitX;

  EyeStyle st = (scene == SC_FACE) ? shownStyle : ST_ROUND;
  EyeStyle stL = st, stR = st;
  if (st == ST_WINK) {                               // one eye open, one closed-happy
    stL = vMirror ? ST_ARC_HAPPY : ST_ROUND;
    stR = vMirror ? ST_ROUND : ST_ARC_HAPPY;
  }
  // curiosity: looking far to one side makes the outer eye taller and the far one a bit smaller
  if (cfg.curiosity && scene == SC_FACE) {
    float c = clamp01((fabsf(glanceX) - 3.0f) / 8.0f) * 0.22f;
    if (glanceX > 0) { aR *= 1 + c; aL *= 1 - c * 0.4f; }
    else             { aL *= 1 + c; aR *= 1 - c * 0.4f; }
  }
  drawStyledEye(stL, cxL, cy, w, (int)(h * aL * wobL), s, scale * eyeOpenL, true, now);
  drawStyledEye(stR, cxR, cy, w, (int)(h * aR * wobR), s, scale * eyeOpenR, false, now);
}

// ---------------- Drawing: effects ----------------
static void drawNote(int x, int y) {
  if (x < 0 || x > 120 || y < 6 || y > 60) return;
  u8g2.drawDisc(x, y, 2);
  u8g2.drawVLine(x + 2, y - 7, 7);
  u8g2.drawLine(x + 2, y - 7, x + 5, y - 5);
}

static void drawMiniHeart(int x, int y) {
  if (x < 3 || x > 124 || y < 3 || y > 60) return;
  u8g2.drawDisc(x - 1, y, 1);
  u8g2.drawDisc(x + 1, y, 1);
  u8g2.drawTriangle(x - 2, y, x + 2, y, x, y + 3);
}

void drawFx(uint16_t fx, uint32_t now) {
  if (!fx) return;
  float lx = EYE_LX + cur.dx + glanceX + orbitX + faceOffX, rx = EYE_RX + cur.dx + glanceX + orbitX + faceOffX;
  float ey = EYE_Y + cur.dy + glanceY + orbitY + faceOffY + faceLiftY, hw = cur.w / 2, hh = cur.h / 2;

  if (fx & FX_BLUSH) {
    drawBlush((int)lx, (int)(ey + hh + 6));
    drawBlush((int)rx, (int)(ey + hh + 6));
  }
  if (fx & FX_SPARKLE) {
    drawSparkle((int)(lx - hw - 8), (int)(ey - hh - 2), 1 + (int)(3 * fabsf(sinf(now * 0.006f))));
    drawSparkle((int)(rx + hw + 8), (int)(ey - hh + 2), 1 + (int)(3 * fabsf(sinf(now * 0.006f + 1.8f))));
  }
  if (fx & FX_TEARS) {
    float p = (now % 1600) / 1600.0f;
    drawTear((int)(lx - hw + 3), (int)(ey + hh - 2 + p * 22));
    drawTear((int)(rx + hw - 3), (int)(ey + hh - 2 + fmodf(p + 0.5f, 1.0f) * 22));
  }
  if (fx & FX_STREAM) {                                   // anime tear streams
    int off = (now / 60) % 4;
    for (int y = (int)(ey + hh); y < 64; y += 4) {
      int yy = y + off;
      if (yy < 64) { u8g2.drawVLine((int)(lx - hw + 3), yy, 2); u8g2.drawVLine((int)(rx + hw - 4), yy, 2); }
    }
  }
  if (fx & FX_GLOOM) {
    int off = (now / 120) % 4;
    for (int i = 0; i < 6; i++) {
      int x = 22 + i * 17, len = 4 + (i * 7) % 5;
      for (int y = off; y < len + off; y += 2) u8g2.drawPixel(x, y);
    }
  }
  if (fx & FX_ZZZ) {
    for (int i = 0; i < 3; i++) {
      float p = fmodf(now / 2400.0f + i / 3.0f, 1.0f);
      int s = 3 + (int)(p * 4);
      drawZ((int)(rx + hw + 2 + p * 8 + sinf(p * 6.28f) * 2), (int)(ey - 4 - p * 30), s);
    }
  }
  if (fx & FX_VEIN) {
    float k = 1.0f + 0.3f * fmaxf(0, sinf(now * 0.012f));
    drawVein(rx + hw + 6, ey - hh - 2, k);
  }
  if (fx & FX_DOTS) {
    int n = (now / 450) % 4;
    for (int i = 0; i < n; i++) {
      int x = (int)(rx + hw + 4 + i * 5), y = (int)(ey - hh - 4);
      if (x >= 0 && x + 2 <= 127 && y >= 0) u8g2.drawBox(x, y, 2, 2);
    }
  }
  if (fx & FX_PUFF) {
    uint32_t c = now % 4000;
    if (c < 1200) {
      float p = c / 1200.0f;
      int x = (int)(lx - hw - 4 - p * 12), y = (int)(ey + hh - 2 - p * 4);
      int r = (int)(3 - p * 2);
      if (x - 6 >= 0 && y + 4 < 64) { u8g2.drawCircle(x, y, r + 1); u8g2.drawCircle(x - 4, y + 1, r); }
    }
  }
  if (fx & FX_SWEAT) drawTear((int)(rx + hw + 5), (int)(ey - hh + 4 + (now / 150) % 6));
  if (fx & FX_QUESTION) {
    int x = (int)(rx + hw + 3), y = (int)(ey - hh + 2 + sinf(now * 0.006f) * 2);
    if (x < 120 && y > 10) { u8g2.setFont(u8g2_font_helvB10_tf); u8g2.drawStr(x, y, "?"); }
  }
  if (fx & FX_EXCLAIM) {
    int x = (int)(rx + hw + 4), y = (int)(ey - hh + 2);
    if ((now / 250) % 2 == 0 && x < 122 && y > 10) { u8g2.setFont(u8g2_font_helvB10_tf); u8g2.drawStr(x, y, "!"); }
  }
  if (fx & FX_NOTE) {
    float p = (now % 3000) / 3000.0f;
    if (p < 0.8f) drawNote((int)(rx + hw + 4 + p * 8), (int)(ey - 2 - p * 22));
  }
  if (fx & FX_STEAM) {
    for (int i = 0; i < 2; i++) {
      float p = fmodf(now / 900.0f + i * 0.5f, 1.0f);
      int y = (int)(ey - hh - 4 - p * 14);
      int r = 1 + (int)(p * 3);
      if (y - r > 0) { u8g2.drawCircle((int)(lx - hw - 2), y, r); u8g2.drawCircle((int)(rx + hw + 2), y, r); }
    }
  }
  if (fx & FX_HEARTS) {
    for (int i = 0; i < 3; i++) {
      float p = fmodf(now / 2200.0f + i / 3.0f, 1.0f);
      int x = (i == 1) ? 64 + (int)(sinf(p * 6.28f) * 3) : (i == 0 ? (int)(lx - hw - 6) : (int)(rx + hw + 6));
      drawMiniHeart(x, (int)(ey + hh - p * 40));
    }
  }
  if (fx & FX_BUBBLE) {                                   // sleep bubble
    int r = 2 + (int)(4 * (0.5f + 0.5f * sinf(now * 0.0025f)));
    int x = (int)(rx - hw / 2 + 6), y = (int)(ey + hh + 6);
    if (y + r < 64) u8g2.drawCircle(x, y, r);
  }
}

// ---------------- Per-frame update ----------------
// one eye at a time: each eye eases toward its own open amount
float eyeOpenTL = 1, eyeOpenTR = 1;
static uint32_t peekUntil = 0;
void oneEyePeek(uint32_t ms) { peekUntil = millis() + ms; }

void updateFace(uint32_t now) {
  mouthTick(now);
  if (now < peekUntil) { eyeOpenTL = 0.08f; eyeOpenTR = 1; }             // left eye shut, right eye peeks
  eyeOpenL += (eyeOpenTL - eyeOpenL) * 0.3f;
  eyeOpenR += (eyeOpenTR - eyeOpenR) * 0.3f;
  eyeOpenTL = eyeOpenTR = 1;                                              // acts set them again each frame
  if (now >= nextOrbit) {
    static const int8_t OX[] = { 0, 2, 2, 0, -2, -2, -2, 0, 2 }, OY[] = { 0, 0, 1, 1, 1, 0, -1, -1, -1 };
    static uint8_t step = 0;
    step = (step + 1) % 9;
    orbitX = OX[step]; orbitY = OY[step];
    nextOrbit = now + 120000;
  }
  EyeShape t = sceneTarget(now);

  // drawing style changes happen at the closed point of a quick blink
  EyeStyle wantStyle = (scene == SC_FACE) ? EXPRS[shownExpr].style : ST_ROUND;
  if (wantStyle != pendingStyle) {
    pendingStyle = wantStyle;
    if (!blinking) { blinking = true; blinkStart = now; }
    styleSwitchAt = now + BLINK_MS / 2;
  }
  if (shownStyle != pendingStyle && now >= styleSwitchAt) shownStyle = pendingStyle;

  // squash-and-stretch spring; "big" expressions squash first (anticipation)
  uint8_t key = (scene == SC_FACE) ? (uint8_t)shownExpr : (uint8_t)(100 + scene);
  if (key != lastKey) {
    bool big = (scene == SC_FACE) && EXPRS[shownExpr].big;
    popVel = big ? -0.28f : 0.3f;
    if (scene == SC_FACE) mouthOnExpr(shownExpr, now);
    if (actRunning()) popVel *= 0.4f;                 // during an act: quick, light changes
    lastKey = key;
  }
  popVel += -0.25f * pop;
  popVel *= 0.75f;
  pop += popVel;

  const float k = actRunning() ? 0.4f : 0.25f;      // acts switch faces faster
  cur.w        = approach(cur.w,        t.w,        k);
  cur.h        = approach(cur.h,        t.h,        k);
  cur.r        = approach(cur.r,        t.r,        k);
  cur.dx       = approach(cur.dx,       t.dx,       k);
  cur.dy       = approach(cur.dy,       t.dy,       k);
  cur.lidTop   = approach(cur.lidTop,   t.lidTop,   k);
  cur.lidAngry = approach(cur.lidAngry, t.lidAngry, k);
  cur.lidSad   = approach(cur.lidSad,   t.lidSad,   k);
  cur.happyCut = approach(cur.happyCut, t.happyCut, k);
  cur.lidBot   = approach(cur.lidBot,   t.lidBot,   k);
  cur.asym     = approach(cur.asym,     t.asym,     k);

  // glances: random targets, reached with a little overshoot (follow-through)
  if (!sceneGlance && now >= nextGlance) {
    bool dart = (scene == SC_FACE && shownAnim == AN_DART);
    int range = dart ? 14 : (EXPRS[shownExpr].family == BORED ? 12 : 8);
    glanceTX = random(-range, range + 1);
    glanceTY = random(-3, 4);
    bool calm = (attention != AT_ACTIVE);
    nextGlance = now + (dart ? random(250, 600) : calm ? random(3000, 9000) : random(1500, 5000));
  }
  glanceVX = (glanceVX + (glanceTX - glanceX) * 0.18f) * 0.68f;
  glanceVY = (glanceVY + (glanceTY - glanceY) * 0.18f) * 0.68f;
  glanceX += glanceVX;
  glanceY += glanceVY;

  if (scene != SC_WAKE) {
    if (!blinking && now >= nextBlink) { blinking = true; blinkStart = now; }
    if (blinking && now - blinkStart > BLINK_MS) {
      blinking = false;
      nextBlink = now + random(2000, 6000);
    }
  }

  shakeX = (scene == SC_FACE && shownExpr == E_ANGRY && sinf(now * 0.012f) > 0.8f) ? (int)random(-1, 2) : 0;
}
