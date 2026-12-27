// moodacts.cpp - small scenes for how YOU are (set on the phone, see you.cpp).
//
// WORK (you: busy, and one option during Focus)
//   The bot works on its own laptop next to you. Two views, picked per session:
//     front : it peeks over the lid, eyes low and focused, both hands typing at the sides
//     side  : it turns to a laptop on its right, one hand on the keys, screen light on its face
//   Typing comes in bursts with pauses; sometimes it stops to think (eyes up, "thinking");
//   a small pill says what it's doing (or the Focus time left). Every 1-2 min it glances up at you.
//   When a stretch of work is done it hops and throws confetti.
//   Busy: sessions of 3-6 min with 4-8 min of normal face between. Tap: it looks up and waves;
//   tap again within 3 s to let it finish.
//
// COFFEE (you: tired; first one soon after you pick it, then every 15-25 min)
//   Heavy eyes, nods off and jolts awake, the hand brings a mug from the corner, blows on it,
//   sips with eyes closed, perks up, then sits content with the steam rising. ~15 s.
//
// Settings: work_side (% side view), work_focus (% of Focus sessions shown as work).
// Commands: act work [front|side], act coffee
#include "deskbot.h"

enum MActId : uint8_t { MA_NONE, MA_WORK, MA_COFFEE };
static MActId ma = MA_NONE;
static uint32_t t0 = 0, endAt = 0, lastEnd = 0, nextWork = 0, nextCoffee = 0;
static bool sideView = false, forFocus = false;
static uint8_t lastYou = 0;

static float smooth(float p) { p = clamp01(p); return p * p * (3 - 2 * p); }
static uint32_t rnd(uint32_t a, uint32_t b) { return a + (uint32_t)random((long)(b - a + 1)); }

// ---------------- WORK: a little "script" made of beats, built as it goes ----------------
enum WBeat : uint8_t { WB_IN, WB_TYPE, WB_PAUSE, WB_THINK, WB_GLANCE, WB_WAVE, WB_OUT, WB_DONE };
static WBeat beat = WB_IN;
static uint32_t beatT0 = 0, beatLen = 0, wGlanceAt = 0, lastTap = 0;
static uint8_t wordIdx = 0, tapSide = 0;
static uint32_t nextKey = 0, keyDownUntil[2] = { 0, 0 };
static const char* const WORDS[] = { "typing", "reading", "fixing", "testing", "building", "notes" };
static const uint16_t IN_MS = 800, OUT_MS = 700, DONE_MS = 1900;

static void wbeat(WBeat b, uint32_t now, uint32_t len) { beat = b; beatT0 = now; beatLen = len; }

static void nextWorkBeat(uint32_t now) {
  if (now + 2500 >= endAt && !forFocus) { wbeat(WB_OUT, now, OUT_MS); return; }
  if (now >= wGlanceAt) { wGlanceAt = now + rnd(60000, 120000); wbeat(WB_GLANCE, now, 1700); return; }
  long r = random(100);
  if (beat == WB_TYPE) {
    if (r < 18) wbeat(WB_THINK, now, rnd(2500, 4500));
    else        wbeat(WB_PAUSE, now, rnd(400, 2200));
  } else {
    if (beat == WB_THINK || random(100) < 35) wordIdx = random(COUNT_OF(WORDS));
    wbeat(WB_TYPE, now, rnd(700, 3200));
  }
}

static void startWork(uint32_t now, bool focus, int view) {
  actStop();
  if (scene != SC_FACE) goScene(SC_FACE);
  ma = MA_WORK; t0 = now; forFocus = focus;
  sideView = view >= 0 ? view == 1 : (random(100) < cfg.work_side);
  endAt = focus ? 0xFFFFFFFFUL : now + rnd(180000, 360000);
  if (!focus) nextWork = endAt + rnd(240000, 480000);      // busy: next session 4-8 min after this one
  wGlanceAt = now + rnd(40000, 90000);
  wordIdx = random(COUNT_OF(WORDS));
  wbeat(WB_IN, now, IN_MS);
  Serial.printf("act: work (%s%s)\n", sideView ? "side" : "front", focus ? ", focus" : "");
}

// ---------------- COFFEE beats ----------------
enum CBeat : uint8_t { CB_HEAVY, CB_NOD, CB_JOLT, CB_BRING, CB_BLOW, CB_SIP, CB_PERK, CB_ENJOY, CB_AWAY, CB_COUNT };
static const uint16_t CDUR[CB_COUNT] = { 1800, 1500, 500, 1300, 1800, 1900, 1100, 3000, 1100 };
static uint32_t cEnd[CB_COUNT];
static void startCoffee(uint32_t now) {
  actStop();
  if (scene != SC_FACE) goScene(SC_FACE);
  ma = MA_COFFEE; t0 = now;
  uint32_t a = 0;
  for (int i = 0; i < CB_COUNT; i++) { a += CDUR[i]; cEnd[i] = a; }
  Serial.println("act: coffee");
}
static uint8_t cbeat(uint32_t t, float& p) {
  uint32_t s = 0;
  for (uint8_t i = 0; i < CB_COUNT; i++) {
    if (t < cEnd[i]) { p = (float)(t - s) / CDUR[i]; return i; }
    s = cEnd[i];
  }
  p = 1; return CB_COUNT;
}

// ---------------- Public ----------------
bool moodActRunning() { return ma != MA_NONE; }
const char* moodActName() { return ma == MA_WORK ? "work" : ma == MA_COFFEE ? "coffee" : "none"; }
const char* moodActKind() { return ma == MA_WORK ? (sideView ? "side" : "front") : ""; }

void moodActStop() {
  if (ma == MA_NONE) return;
  ma = MA_NONE; lastEnd = millis(); forFocus = false;
  faceOffX = faceOffY = 0; faceScale = 1;
}

void moodActStart(const char* what, uint32_t now) {
  if (!strncmp(what, "work", 4)) {
    const char* v = what + 4; while (*v == ' ') v++;
    startWork(now, false, !strcmp(v, "side") ? 1 : !strcmp(v, "front") ? 0 : -1);
  } else if (!strcmp(what, "coffee")) startCoffee(now);
}

// Focus asks: show this session as work? (rolled once per focus phase)
void moodActFocus(bool on) {
  if (on && ma != MA_WORK) startWork(millis(), true, -1);
  else if (!on && ma == MA_WORK && forFocus) moodActStop();
}
bool moodActFocusView() { return ma == MA_WORK && forFocus; }

// a stretch of focus work is done: hop + confetti, then Focus goes on to its break
void moodActCelebrate() { if (ma == MA_WORK) wbeat(WB_DONE, millis(), DONE_MS); }

int moodActProgress() {
  if (ma == MA_COFFEE) return (int)min(100UL, (unsigned long)(millis() - t0) * 100UL / cEnd[CB_COUNT - 1]);
  if (ma == MA_WORK && !forFocus) return (int)min(100UL, (unsigned long)(millis() - t0) * 100UL / (endAt - t0));
  return -1;
}

void moodActInterrupt(uint32_t now) {
  if (ma == MA_COFFEE) {                              // a tap: it finishes the sip and puts the mug away
    float p; uint8_t b = cbeat(now - t0, p);
    if (b < CB_ENJOY) t0 = now - cEnd[CB_ENJOY];
    return;
  }
  if (ma != MA_WORK || forFocus) return;             // in Focus, taps belong to the timer (pause)
  if (now - lastTap < 3000 && !forFocus) { wbeat(WB_OUT, now, OUT_MS); return; }   // second tap: wrap up
  lastTap = now;
  if (beat != WB_IN && beat != WB_OUT && beat != WB_DONE) wbeat(WB_WAVE, now, 1600);
}

// ---------------- Face (expression, where the eyes are and look) ----------------
bool moodActFace(uint32_t now, ExprId& want, uint16_t& fx) {
  if (ma == MA_NONE) return false;
  fx = 0;
  faceScale = 1; faceOffX = 0; faceOffY = 0;
  if (ma == MA_COFFEE) {
    float p; uint8_t b = cbeat(now - t0, p);
    if (b >= CB_COUNT) { moodActStop(); Serial.println("act: coffee done"); return false; }
    glanceTX = 0; glanceTY = 0;
    switch (b) {
      case CB_HEAVY: want = E_DROWSY; break;
      case CB_NOD:   want = E_SLEEPY; faceOffY = 4 * smooth(p); eyeOpenTL = eyeOpenTR = 1 - 0.8f * p; break;
      case CB_JOLT:  want = E_SURPRISED; faceOffY = 4 * (1 - smooth(p * 2)); break;
      case CB_BRING: want = E_DROWSY; glanceTX = 6 * smooth(p); glanceTY = 3; break;
      case CB_BLOW:  want = E_FOCUSED; glanceTX = 6; glanceTY = 4; break;
      case CB_SIP:   want = E_CALM; eyeOpenTL = eyeOpenTR = 0.12f; break;
      case CB_PERK:  want = p < 0.35f ? E_SURPRISED : E_JOY; faceOffY = -2 * sinf(p * PI); break;
      case CB_ENJOY: want = E_CALM; break;
      default:       want = E_HAPPY; break;
    }
    return true;
  }
  // WORK
  if (forFocus && mode != MODE_FOCUS) { moodActStop(); return false; }   // Focus ended some other way
  uint32_t bt = now - beatT0;
  if (beat == WB_OUT && bt >= beatLen) {
    if (forFocus) { wbeat(WB_TYPE, now, 1000); }
    else { wbeat(WB_DONE, now, DONE_MS); }
  } else if (beat == WB_DONE && bt >= beatLen) {
    if (forFocus) wbeat(WB_IN, now, IN_MS);           // Focus decides what comes next
    else { moodActStop(); Serial.println("act: work done"); return false; }
  } else if (beat != WB_OUT && beat != WB_DONE && bt >= beatLen) {
    nextWorkBeat(now);
  }
  bt = now - beatT0;
  if (sideView) { faceOffX = -16; glanceTX = 10; glanceTY = 4; }
  else          { faceOffY = -11; glanceTX = 0;  glanceTY = 4; }
  want = E_FOCUSED;
  switch (beat) {
    case WB_THINK:  want = E_THINKING; glanceTX = sideView ? 2 : -8; glanceTY = sideView ? -2 : 3; break;
    case WB_PAUSE:  want = random(100) < 2 ? E_CURIOUS : E_FOCUSED; break;
    case WB_GLANCE: case WB_WAVE:
      want = beat == WB_WAVE ? E_HAPPY : E_CURIOUS;
      glanceTX = 0; glanceTY = -2;
      if (sideView) faceOffX = -16 * (1 - smooth(min(1.0f, bt / 300.0f)) * smooth(min(1.0f, (beatLen - bt) / 300.0f)));
      faceOffY = sideView ? -6 : -13;
      break;
    case WB_DONE: {
      want = E_JOY;
      float q = (float)bt / DONE_MS;
      faceOffY = -9 * fabsf(sinf(q * PI * 2));          // two little hops
      faceOffX = 0; glanceTX = 0; glanceTY = 0;
      break;
    }
    default: break;
  }
  return true;
}

// ---------------- Drawing ----------------
static void frameRR(int x, int y, int w, int h, int r) {
  fillRRect(x, y, w, h, r);
  u8g2.setDrawColor(0); fillRRect(x + 1, y + 1, w - 2, h - 2, max(0, r - 1)); u8g2.setDrawColor(1);
}

static void drawHeart(int x, int y) {                // our little sticker on the lid
  clipPx(x - 2, y); clipPx(x - 1, y - 1); clipPx(x + 1, y - 1); clipPx(x + 2, y);
  clipSpan(x - 2, x + 2, y); clipSpan(x - 1, x + 1, y + 1); clipPx(x, y + 2); clipPx(x, y - 0);
}

static void tapMark(int x, int y) { clipLine(x - 3, y, x - 5, y - 2); clipLine(x, y - 1, x, y - 4); clipLine(x + 3, y, x + 5, y - 2); }

// the pill: what it's doing (or the Focus time left)
static void drawPill(int cx, int y, uint32_t now) {
  char b[16];
  if (forFocus) {
    uint32_t left = focusLeftMs() / 1000;
    snprintf(b, sizeof(b), "%02lu:%02lu", (unsigned long)(left / 60), (unsigned long)(left % 60));
  } else {
    const char* w = beat == WB_THINK ? "thinking" : (beat == WB_GLANCE || beat == WB_WAVE) ? "hi!" : WORDS[wordIdx];
    int dots = (beat == WB_TYPE || beat == WB_THINK) ? (int)((now / 350) % 4) : 0;
    snprintf(b, sizeof(b), "%s%.*s", w, dots, "...");
  }
  u8g2.setFont(u8g2_font_4x6_tf);
  int w = u8g2.getStrWidth(forFocus ? b : "building...") + 8;   // steady width while the dots move
  frameRR(cx - w / 2, y, w, 9, 4);
  u8g2.drawStr(cx - w / 2 + 4, y + 7, b);
}

static void keys(uint32_t now) {                      // which hand is pressing a key right now
  if (beat != WB_TYPE) return;
  if (now >= nextKey) {
    tapSide = random(100) < 55 ? tapSide ^ 1 : tapSide;
    keyDownUntil[tapSide] = now + 80;
    nextKey = now + rnd(70, 190);
  }
}

static void drawConfetti(uint32_t bt) {
  float q = bt / 1000.0f;
  for (int i = 0; i < 16; i++) {
    float a = -PI / 2 + (i - 7.5f) * 0.17f;
    float v = 55 + (i * 37 % 25);
    int x = 64 + (int)(cosf(a) * v * q);
    int y = 24 + (int)(sinf(a) * v * q + 60 * q * q);
    if (i % 3 == 0) { clipPx(x, y); clipPx(x + 1, y); clipPx(x, y + 1); clipPx(x + 1, y + 1); }
    else if (i % 3 == 1) clipLine(x, y, x + 2, y + 1);
    else { clipPx(x, y); clipPx(x, y + 1); clipPx(x, y + 2); }
  }
}

static void drawWork(uint32_t now) {
  uint32_t bt = now - beatT0;
  float k = 1;                                         // 0 = laptop away, 1 = in place
  if (beat == WB_IN) k = smooth((float)bt / IN_MS);
  if (beat == WB_OUT) k = 1 - smooth((float)bt / OUT_MS);
  if (beat == WB_DONE) k = 0;
  keys(now);
  bool lUp = now >= keyDownUntil[0], rUp = now >= keyDownUntil[1];
  bool waving = beat == WB_WAVE;
  if (k > 0.01f) {
    if (!sideView) {
      int dy = (int)lroundf(40 * (1 - k));             // slides up from below
      u8g2.setDrawColor(0); fillRRect(26, 34 + dy, 76, 30, 4); u8g2.setDrawColor(1);   // hides the lower eyes
      frameRR(28, 36 + dy, 72, 22, 4);                  // the lid, seen from behind
      drawHeart(88, 42 + dy);
      if (beat == WB_TYPE || beat == WB_THINK || beat == WB_PAUSE)            // screen light over the top edge
        for (int x = 34; x < 96; x += 3) clipPx(x, 34 + dy - ((x / 3 + now / 300) % 2));
      fillRRect(20, 58 + dy, 88, 5, 2);                 // keyboard base
      int ly = 51 + (lUp ? 0 : 3) + dy, ry = 51 + (rUp ? 0 : 3) + dy;
      if (waving) ry = 40 + (int)(4 * sinf(bt / 90.0f)) + dy;
      drawMittenSz(22, ly, 1, 14, 15);
      drawMittenSz(106, ry, -1, 14, 15);
      if (!lUp) tapMark(22, ly - 11);
      if (!rUp && !waving) tapMark(106, ry - 11);
    } else {
      int dx = (int)lroundf(50 * (1 - k));             // slides in from the right
      int bx = 82 + dx;
      fillRRect(bx, 57, 42, 4, 2);                      // base on the desk
      for (int w = 0; w < 2; w++) {                      // lid: two edges 4 px apart, joined at the top
        clipLine(bx + 38 + w, 57, bx + 26 + w, 22);
        clipLine(bx + 42 + w, 57, bx + 30 + w, 22);
      }
      clipLine(bx + 26, 22, bx + 31, 22);
      if (beat == WB_TYPE || beat == WB_THINK || beat == WB_PAUSE) {            // light from the screen
        for (int r = 0; r < 3; r++) {
          int y = 30 + r * 9, len = 10 + r * 2;
          for (int x = bx + 24 - len; x < bx + 24 - r * 2; x += 2) clipPx(x - (int)((now / 200) % 2), y + (x & 1));
        }
      }
      int hy = 51 + ((lUp && rUp) ? 0 : 3);
      if (waving) hy = 38 + (int)(4 * sinf(bt / 90.0f));
      drawMittenSz(bx + 10, hy, -1, 14, 15);
      if (!(lUp && rUp) && !waving) tapMark(bx + 10, hy - 11);
      u8g2.drawHLine(0, 62, 128);                       // the desk
    }
  }
  if (beat == WB_DONE) {
    drawConfetti(bt);
    drawSparkle(14, 14, 2 + (int)((bt / 120) % 3)); drawSparkle(114, 16, 2 + (int)((bt / 150) % 3));
  } else if (k > 0.6f) {
    drawPill(sideView ? 96 : 64, 0, now);
  }
}

// a mug drawn as a shape we test pixel by pixel, so it can tilt while sipping
static bool inMug(float u, float v, bool inner) {     // u, v in mug space: body 16 x 15, handle on the left
  float g = inner ? 1.3f : 0;
  float bot = v > 4.5f ? (v - 4.5f) * 0.6f : 0;         // slightly rounded bottom
  if (u >= -8 + g + bot && u <= 8 - g - bot && v >= -7.5f + g && v <= 7.5f - g) return true;
  float hx = u + 9.5f, hy = v + 0.5f, d = sqrtf(hx * hx + hy * hy);   // handle ring
  if (!inner && d <= 4.6f && d >= 2.4f && u < -7) return true;
  return false;
}
static void drawMug(int cx, int cy, float tilt) {
  float c = cosf(tilt), s = sinf(tilt);
  for (int y = -12; y <= 12; y++)
    for (int x = -12; x <= 14; x++) {
      float u = x * c + y * s, v = -x * s + y * c;      // screen -> mug space
      bool out = inMug(u, v, false), in = inMug(u, v, true);
      if (out && !in) clipPx(cx + x, cy + y);
      else if (in) { u8g2.setDrawColor(0); clipPx(cx + x, cy + y); u8g2.setDrawColor(1); }
    }
  for (int x = -5; x <= 5; x++) {                      // the coffee line near the rim
    float u = x, v = -4.5f;
    clipPx(cx + (int)lroundf(u * c - v * s), cy + (int)lroundf(u * s + v * c));
  }
  drawHeart(cx + (int)lroundf(1 * c - 1.5f * s), cy + (int)lroundf(1 * s + 1.5f * c));
}
// steam: three wavy wisps that rise, sway and fade; bend > 0 blows them to the right
static void drawSteam(int x, int y, uint32_t now, float bend, float strength) {
  for (int w = 0; w < 3; w++) {
    float ph = fmodf(now / 1600.0f + w * 0.37f, 1.0f);        // where this wisp is in its rise
    int len = (int)(7 * strength * (1 - ph * 0.6f));          // shorter as it fades
    for (int i = 0; i < len; i++) {
      float q = ph + i * 0.045f;
      if (q > 1) break;
      int py = y - (int)(q * 18);
      int px = x - 4 + w * 4 + (int)lroundf(1.6f * sinf(q * 10 + w * 2.1f + now / 400.0f) + bend * q * 14);
      clipPx(px, py);
    }
  }
}

static void drawCoffee(uint32_t now) {
  float p; uint8_t b = cbeat(now - t0, p);
  if (b >= CB_COUNT) return;
  float mx = 132, my = 50, tilt = 0, blow = 0, steam = 0.9f;
  switch (b) {
    case CB_HEAVY: case CB_NOD: case CB_JOLT: return;
    case CB_BRING: { float q = smooth(p); mx = 140 - 32 * q; my = 55; break; }
    case CB_BLOW:  mx = 108; my = 55; blow = 1; break;
    case CB_SIP:   { float q = smooth(min(1.0f, p * 2.5f)) * smooth(min(1.0f, (1 - p) * 3)); mx = 108 - 30 * q; my = 55 - 8 * q; tilt = 0.6f * q; steam = 0.4f; break; }
    case CB_PERK:  mx = 108; my = 55; break;
    case CB_ENJOY: mx = 108; my = 55; break;
    case CB_AWAY:  { float q = smooth(p); mx = 108 + 32 * q; my = 55; break; }
    default: break;
  }
  int ix = (int)lroundf(mx), iy = (int)lroundf(my);
  if (tilt < 0.3f) drawSteam(ix, iy - 10, now, blow, steam);
  drawMug(ix, iy, tilt);
  drawMittenSz(ix + 11, iy + 3, -1, 11, 12);           // the hand holds the mug from the right
  if (blow > 0) {                                       // little puffs of breath toward the mug
    int o = (int)((now / 120) % 4);
    clipLine(ix - 20 + o, iy - 15, ix - 16 + o, iy - 15);
    clipLine(ix - 21 + o, iy - 11, ix - 17 + o, iy - 11);
  }
  if (b == CB_PERK && p > 0.35f) { drawSparkle(26, 14, 3); drawSparkle(102, 12, 2); }
  if (b == CB_ENJOY && p > 0.4f) {                     // a happy puff: "ahh"
    u8g2.setFont(u8g2_font_4x6_tf); u8g2.drawStr(8, 12, "ahh");
  }
}

void moodActDraw(uint32_t now) {
  if (ma == MA_WORK) drawWork(now);
  else if (ma == MA_COFFEE) drawCoffee(now);
}

// ---------------- When ----------------
bool moodActTick(uint32_t now) {
  uint8_t you = userMood();
  if (you != lastYou) {                              // you just changed it: first scene soon
    lastYou = you;
    if (you == UM_BUSY)  nextWork = now + 4000;
    if (you == UM_TIRED) nextCoffee = now + 4000;
    if (ma == MA_WORK && !forFocus && you != UM_BUSY) wbeat(WB_OUT, now, OUT_MS);
  }
  if (ma != MA_NONE) return false;
  if (actRunning() || asleep || portalActive || scene != SC_FACE || mode != MODE_FACE) return false;
  if (attention == AT_NIGHT || now < reactionUntil) return false;
  if (you == UM_BUSY && now >= nextWork) {
    startWork(now, false, -1);
    return true;
  }
  if (you == UM_TIRED && now >= nextCoffee && now - lastInteraction > 3000) {
    startCoffee(now);
    nextCoffee = now + rnd(15UL * 60000UL, 25UL * 60000UL);
    return true;
  }
  return false;
}
