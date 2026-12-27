// acts.cpp - short animated stories played on the face ("acts").
// v1.1: the engine + the music act (hand fetches the headset from the hidden right corner,
// puts it on, nods to the beat, then puts it back).
#include "deskbot.h"

float faceOffX = 0, faceOffY = 0;        // whole-face offset (nod, sway); used by drawEyes/drawFx
float faceScale = 1, faceLiftY = 0;      // whole-face scale (bed) and lift (mouth moments)

enum ActId : uint8_t { ACT_NONE, ACT_MUSIC };
static const char* const ACT_NAMES[] = { "none", "music" };
static ActId act = ACT_NONE;
static uint32_t actT0 = 0, lastMusic = 0, nextRoll = 0;
static bool musicHold = false;              // Spotify: keep listening while your music plays
static uint32_t spSnoozeUntil = 0, titleUntil = 0, titleTrack = 0;

// ---------------- Clipped drawing (u8g2 coordinates are unsigned: negatives must not reach it) ----------------
void clipSpan(int x0, int x1, int y) {
  if (y < 0 || y > 63) return;
  if (x0 < 0) x0 = 0;
  if (x1 > 127) x1 = 127;
  if (x1 >= x0) u8g2.drawHLine(x0, y, x1 - x0 + 1);
}
void clipPx(int x, int y) { if (x >= 0 && x < 128 && y >= 0 && y < 64) u8g2.drawPixel(x, y); }

void clipLine(int x0, int y0, int x1, int y1) {
  int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, err = dx + dy;
  for (;;) {
    clipPx(x0, y0);
    if (x0 == x1 && y0 == y1) break;
    int e2 = 2 * err;
    if (e2 >= dy) { err += dy; x0 += sx; }
    if (e2 <= dx) { err += dx; y0 += sy; }
  }
}

// filled rounded rectangle, clipped to the screen
void fillRRect(int x, int y, int w, int h, int r) {
  if (w <= 0 || h <= 0) return;
  r = min(r, min(w, h) / 2);
  for (int j = 0; j < h; j++) {
    int inset = 0;
    int dyTop = r - j, dyBot = j - (h - 1 - r);
    int d = max(dyTop, dyBot);
    if (d > 0) inset = r - (int)sqrtf((float)(r * r - d * d));
    clipSpan(x + inset, x + w - 1 - inset, y + j);
  }
}
void fillDisc(int cx, int cy, int r) {
  for (int j = -r; j <= r; j++) { int s = (int)sqrtf((float)(r * r - j * j)); clipSpan(cx - s, cx + s, cy + j); }
}

// ---------------- Props ----------------
// Mitten hand: soft filled shape, 3 finger grooves, thumb on one side. A black rim keeps it
// readable when it passes over the eyes or the headset.
void drawMittenSz(int cx, int cy, int thumbSide, int W, int H) {
  int x = cx - W / 2, y = cy - H / 2, tr = max(2, W / 4);
  u8g2.setDrawColor(0);
  fillRRect(x - 2, y - 2, W + 4, H + 4, W / 2);
  fillDisc(cx + thumbSide * (W / 2), cy + 2, tr + 2);
  u8g2.setDrawColor(1);
  fillRRect(x, y, W, H, W * 7 / 18);
  fillDisc(cx + thumbSide * (W / 2), cy + 2, tr);               // thumb
  u8g2.setDrawColor(0);
  int gl = max(3, H * 3 / 10);
  for (int i = 1; i <= 3; i++) { int gx = x + W * i / 4; for (int k = 0; k < gl; k++) clipPx(gx, y + k); }
  if (W >= 14) for (int k = -2; k <= 2; k++) clipPx(cx + thumbSide * (W / 2 - 3), cy + 2 + k);   // thumb crease
  u8g2.setDrawColor(1);
}
void drawMitten(int cx, int cy, int thumbSide) { drawMittenSz(cx, cy, thumbSide, 18, 20); }

// Headset in 3D: band = half ellipse, cups at its ends.
// (cx, cy) = point between the cups, s = perspective scale, yaw = turn (0 = facing us).
struct Headset { float cx, cy, s, yaw, band; };   // band: 1 = full headband, 0 = hidden (worn)
static void drawHeadset(const Headset& h) {
  float c = cosf(h.yaw), sn = fabsf(sinf(h.yaw));
  float rx = 54 * h.s * c, ry = 30 * h.s;
  if (h.band > 0.02f) {                                         // thin band; retracts into the cups as it goes on
    float reach = 0.5f * PI * h.band;
    for (int side = 0; side < 2; side++) {
      int prevX = 0, prevY = 0;
      for (int i = 0; i <= 12; i++) {
        float a = reach * i / 12.0f;
        if (side) a = PI - a;
        int x = (int)lroundf(h.cx + rx * cosf(a)), y = (int)lroundf(h.cy - ry * sinf(a));
        if (i) clipLine(prevX, prevY, x, y);
        prevX = x; prevY = y;
      }
    }
  }
  float cupK = 1 + 0.25f * (1 - h.band);                       // ear cups grow to 1.25x once it is on the head
  int cw = max(3, (int)lroundf((8 * c + 16 * sn) * h.s * cupK)), ch = max(4, (int)lroundf(20 * h.s * cupK));
  for (int side = -1; side <= 1; side += 2) {
    int x = (int)lroundf(h.cx + side * rx) - cw / 2, y = (int)lroundf(h.cy) - ch / 2 + (int)lroundf(4 * h.s);
    fillRRect(x, y, cw, ch, max(1, cw / 2));
    if (cw >= 7) {                                              // cushion line on the inner side
      u8g2.setDrawColor(0);
      int lx = side < 0 ? x + cw - 3 : x + 2;
      for (int k = 3; k < ch - 3; k++) clipPx(lx, y + k);
      u8g2.setDrawColor(1);
    }
  }
}

static void drawNote(int x, int y, bool dbl) {
  fillDisc(x, y, 2);
  for (int k = 0; k < 7; k++) clipPx(x + 2, y - k);
  if (dbl) {
    fillDisc(x + 6, y + 1, 2);
    for (int k = 0; k < 7; k++) clipPx(x + 8, y + 1 - k);
    clipLine(x + 2, y - 7, x + 8, y - 6);
    clipLine(x + 2, y - 6, x + 8, y - 5);
  } else {
    clipLine(x + 2, y - 7, x + 5, y - 4);
  }
}

// ---------------- Music act timeline ----------------
enum { P_LOOK, P_REACH, P_INTO, P_RUMMAGE, P_BRING, P_PLACE, P_LEAVE, P_LISTEN, P_RETURN, P_LIFT, P_AFTER, P_COUNT };
static uint32_t phaseEnd[P_COUNT];
static const uint32_t BEAT_MS = 600;                              // ~100 BPM nod

struct Pose {
  bool hand, holding, headset;
  float hx, hy;                     // hand centre
  Headset hs;
  ExprId expr;
  uint16_t fx;
  float lookX, lookY;               // where the eyes look (glance target)
  float nodY, swayX;
};

static float smooth(float p) { p = clamp01(p); return p * p * (3 - 2 * p); }
static float lerp2(float a, float b, float p) { return a + (b - a) * p; }

static void startTimeline(uint32_t listenMs) {
  const uint32_t D[P_COUNT] = { 600, 800, 500, 700, 1300, 600, 600, listenMs, 700, 1000, 900 };
  uint32_t t = 0;
  for (int i = 0; i < P_COUNT; i++) { t += D[i]; phaseEnd[i] = t; }
}

// the headset hangs from the hand at its right cup
static Headset carried(float hx, float hy, float s, float yaw, float band = 1) {
  return { hx - 54 * s * cosf(yaw), hy - 2, s, yaw, band };
}
static const float WORN_X = 64, WORN_Y = 32;
static const float CORNER_X = 150, CORNER_Y = 30;                // the hidden shelf, off the right edge

static void musicPose(uint32_t t, Pose& o) {
  int ph = 0;
  while (ph < P_COUNT - 1 && t >= phaseEnd[ph]) ph++;
  uint32_t ps = ph ? phaseEnd[ph - 1] : 0;
  float p = clamp01((t - ps) / (float)(phaseEnd[ph] - ps));

  o = Pose();
  o.expr = E_CURIOUS; o.fx = 0; o.lookX = 7; o.lookY = -1;
  float yawFar = 1.25f, sFar = 0.45f;

  switch (ph) {
    case P_LOOK:
      o.lookX = 7 * smooth(p * 1.5f);
      break;
    case P_REACH:                                                  // hand rises in the bottom-right
      o.hand = true; o.hx = 118; o.hy = lerp2(80, 52, easeOutBack(p));
      break;
    case P_INTO:                                                   // ...and slips into the hidden corner
      o.hand = true; o.hx = lerp2(118, CORNER_X, p * p); o.hy = lerp2(52, CORNER_Y, p);
      o.lookX = 8;
      break;
    case P_RUMMAGE:
      o.fx = FX_DOTS; o.lookX = 8; o.lookY = -2;
      break;
    case P_BRING: {                                                // comes back with the headset, turning toward us
      float q = smooth(p);
      o.hand = o.holding = o.headset = true;
      o.hx = lerp2(CORNER_X, WORN_X + 54, q);
      o.hy = lerp2(CORNER_Y, WORN_Y - 6, q) - 6 * sinf(PI * q);   // small arc
      o.hs = carried(o.hx, o.hy, lerp2(sFar, 1.0f, q), lerp2(yawFar, 0, q));
      o.expr = E_HAPPY; o.fx = FX_SPARKLE;
      o.lookX = fminf(8, (o.hs.cx - 64) / 5); o.lookY = -2;
      break;
    }
    case P_PLACE: {                                                // settles onto the head
      float q = smooth(p);
      o.hand = o.holding = o.headset = true;
      o.hx = WORN_X + 54; o.hy = lerp2(WORN_Y - 6, WORN_Y, q);
      o.hs = carried(o.hx, o.hy, 1, 0, 1 - smooth((p - 0.4f) / 0.6f));
      o.expr = p < 0.6f ? E_HAPPY : E_JOY; o.fx = FX_BLUSH;
      o.lookX = 0; o.lookY = -3 * (1 - q);
      break;
    }
    case P_LEAVE:                                                  // hand lets go, back to the corner
      o.headset = true; o.hs = { WORN_X, WORN_Y - 2, 1, 0, 0 };
      o.hand = true; o.hx = lerp2(WORN_X + 54, CORNER_X, p * p); o.hy = lerp2(WORN_Y, 10, p);
      o.expr = E_JOY; o.fx = FX_BLUSH; o.lookX = 0; o.lookY = 0;
      break;
    case P_LISTEN: {
      uint32_t lt = t - ps, len = phaseEnd[ph] - ps;
      float in = clamp01(lt / (float)BEAT_MS), out = clamp01((len - lt) / (float)BEAT_MS);
      float amp = fminf(in, out);
      float b = fmodf(lt / (float)BEAT_MS, 1.0f);
      o.nodY = 3.0f * amp * sinf(PI * b) * sinf(PI * b);          // dip on every beat
      o.swayX = 2.0f * amp * sinf(TWO_PI * lt / (4.0f * BEAT_MS)); // slow sway over 4 beats
      o.headset = true; o.hs = { WORN_X, WORN_Y - 2, 1, 0, 0 };
      o.expr = E_JOY; o.fx = FX_BLUSH; o.lookX = 0; o.lookY = 0;
      bool lookAround = musicHold ? (lt % 40000) > 20000 && (lt % 40000) < 22500 : (p > 0.45f && p < 0.56f);
      if (lookAround) { o.expr = E_HAPPY; o.lookX = -6; o.lookY = -2; }   // opens eyes, looks around
      break;
    }
    case P_RETURN:                                                 // hand comes back for the headset
      o.headset = true; o.hs = { WORN_X, WORN_Y - 2, 1, 0, 0 };
      o.hand = true; o.hx = lerp2(CORNER_X, WORN_X + 54, smooth(p)); o.hy = lerp2(10, WORN_Y, smooth(p));
      o.expr = E_JOY; o.fx = FX_BLUSH; o.lookX = 4 * p; o.lookY = 0;
      break;
    case P_LIFT: {                                                 // lifts it off and carries it back, turning away
      float q = smooth(p);
      o.hand = o.holding = o.headset = true;
      o.hx = lerp2(WORN_X + 54, CORNER_X, q);
      o.hy = lerp2(WORN_Y, CORNER_Y, q) - 8 * sinf(PI * q);
      o.hs = carried(o.hx, o.hy, lerp2(1.0f, sFar, q), lerp2(0, yawFar, q), smooth(p / 0.35f));
      o.expr = E_HAPPY; o.lookX = fminf(8, (o.hs.cx - 64) / 5); o.lookY = -1;
      break;
    }
    case P_AFTER:                                                  // content, looks back at you
      o.expr = E_GRATEFUL; o.fx = FX_BLUSH; o.lookX = 8 * (1 - smooth(p)); o.lookY = 0;
      break;
  }
}

#ifdef DESKBOT_SIM
void simTrace(uint32_t t, bool hand, float hx, float hy, bool hs, float cx, float cy, float s);
#endif

// ---------------- Public ----------------
bool actRunning() { return act != ACT_NONE || bedRunning() || skyRunning() || moodActRunning() || catRunning(); }

void actStartMusic(uint32_t now) {
  skyStop();
  startTimeline((uint32_t)cfg.music_s * 1000UL);
  act = ACT_MUSIC; actT0 = now; lastMusic = now; musicHold = false;
  Serial.printf("act: music (%ld s)\n", (long)cfg.music_s);
}

// your Spotify is playing: headset on, and it stays on until the music stops
static void actStartMusicHold(uint32_t now) {
  skyStop();
  startTimeline(6UL * 3600UL * 1000UL);
  act = ACT_MUSIC; actT0 = now; lastMusic = now; musicHold = true; titleTrack = 0;
  Serial.println("act: music (your Spotify)");
}

void actStop() { skyStop(); moodActStop(); catStop(); if (act != ACT_NONE) { act = ACT_NONE; musicHold = false; faceOffX = faceOffY = 0; } }

// a touch during the act: if the headset is on, skip to taking it off; otherwise just stop
void actInterrupt(uint32_t now) {
  if (skyRunning()) { skyInterrupt(now); return; }
  if (moodActRunning()) { moodActInterrupt(now); return; }
  if (catRunning()) { catInterrupt(now); return; }
  if (act != ACT_MUSIC) return;
  uint32_t t = now - actT0;
  if (musicHold && t < phaseEnd[P_LISTEN]) {
    spSnoozeUntil = now + 10UL * 60000UL;           // you tapped: no headset for 10 min even if music plays
    Serial.println("act: music snoozed for 10 min");
  }
  if (t >= phaseEnd[P_LEAVE] && t < phaseEnd[P_LISTEN]) actT0 = now - phaseEnd[P_LISTEN];
  else if (t < phaseEnd[P_RUMMAGE]) actStop();
}

// called from faceTarget(): which expression to show and where to look
bool actFace(uint32_t now, ExprId& want, uint16_t& fx) {
  if (bedRunning()) return bedFace(now, want, fx);
  if (skyRunning()) return skyFace(now, want, fx);
  if (moodActRunning()) return moodActFace(now, want, fx);
  if (catRunning()) return catFace(now, want, fx);
  if (act == ACT_NONE) return false;
  uint32_t t = now - actT0;
  if (t >= phaseEnd[P_COUNT - 1]) { actStop(); Serial.println("act: done"); return false; }
  // Spotify stopped: finish the beat and take the headset off
  if (musicHold && t >= phaseEnd[P_LEAVE] && t + BEAT_MS < phaseEnd[P_LISTEN] && !spotifyPlaying()) {
    actT0 = now - (phaseEnd[P_LISTEN] - BEAT_MS);
    Serial.println("act: your music stopped");
  }
  Pose o; musicPose(t, o);
  want = o.expr; fx = o.fx;
  faceOffX = o.swayX; faceOffY = o.nodY;
  glanceTX = o.lookX; glanceTY = o.lookY;
  return true;
}

// called from render() after the eyes and effects
void actDraw(uint32_t now) {
  if (bedRunning()) { bedDraw(now); return; }
  if (skyRunning()) { skyDraw(now); return; }
  if (moodActRunning()) { moodActDraw(now); return; }
  if (catRunning()) { catDraw(now); return; }
  if (act == ACT_NONE) return;
  uint32_t t = now - actT0;
  Pose o; musicPose(t, o);
  if (o.headset) {
    Headset h = o.hs;
    h.cx += faceOffX; h.cy += faceOffY;
    drawHeadset(h);
    if (t >= phaseEnd[P_LEAVE] && t < phaseEnd[P_LISTEN]) {      // notes drift up from the cups
      uint32_t lt = t - phaseEnd[P_LEAVE];
      for (int i = 0; i < 2; i++) {
        float q = fmodf(lt / 2600.0f + i * 0.5f, 1.0f);
        if (q > 0.85f) continue;
        int side = i ? 1 : -1;                                 // rise inside the band, drifting inward
        int x = (int)(h.cx + side * (46 - q * 16)) - (side > 0 ? 8 : 0);
        int y = (int)(h.cy + 0 - q * 22);
        drawNote(x, y, (lt / 2600 + i) % 2);
      }
      if (musicHold && cfg.sp_title) {                         // song title when it changes
        uint32_t tr = spotifyTrack();
        if (tr && tr != titleTrack) { titleTrack = tr; titleUntil = now + 6000; }
        const char* title = spotifyTitle();
        if (now < titleUntil && title[0]) {
          u8g2.setFont(u8g2_font_5x7_tf);
          int w = u8g2.getStrWidth(title), x;
          if (w <= 112) x = 64 - w / 2;
          else { uint32_t st = 6000 - (titleUntil - now); x = 120 - (int)((st * (w + 16)) / 6000); }
          u8g2.setDrawColor(0); u8g2.drawBox(0, 55, 128, 9); u8g2.setDrawColor(1);
          int skip = 0;                                       // scrolling: skip letters that left the screen
          while (x < 9 && title[skip]) { x += 5; skip++; }    // (5x7 font: every letter is 5 px wide)
          u8g2.drawStr(x, 62, title + skip);
          drawNote(3, 61, false);
        }
      }
    }
  }
  if (o.hand) drawMitten((int)lroundf(o.hx), (int)lroundf(o.hy), -1);
#ifdef DESKBOT_SIM
  simTrace(t, o.hand, o.hx, o.hy, o.headset, o.hs.cx, o.hs.cy, o.hs.s);
#endif
}

// ---------------- Scheduler ----------------
// Chance per minute = rate per hour / 60, times mood, weather and (later) your-mood factors.
static float moodFactor() {
  switch (mood) {
    case HAPPY: return 1.2f;
    case NEUTRAL: return 1.0f;
    case BORED: return 1.4f;
    default: return 0.0f;                                        // not when sad, sleepy or angry
  }
}
static float weatherFactor() {
  if (!weather.valid) return 1.0f;
  switch (weather.cat) {
    case W_RAIN: case W_STORM: case W_CLOUDY: case W_FOG: return 1.3f;   // cosy weather, more music
    default: return 1.0f;
  }
}
static float userMoodFactor() { return userActFactor(); }        // your mood, from the phone (you.cpp)

static bool busyTime() {
  struct tm ti;
  if (!nowTm(ti)) return false;
  return inHourWindow(ti.tm_hour, cfg.busy_on, cfg.busy_off) || isEvening();
}

void actTick(uint32_t now) {
  bedTick(now);
  // your Spotify is playing: put the headset on (not while asleep, in bed, a game or the menu)
  if (!actRunning() && spotifyPlaying() && now >= spSnoozeUntil && !asleep && !portalActive &&
      scene == SC_FACE && mode == MODE_FACE && now - lastInteraction > 3000) {
    actStartMusicHold(now);
    return;
  }
  if (moodActTick(now)) return;                                      // your mood first (busy, tired)
  if (!actRunning() && skyTick(now)) return;
  if (!actRunning() && catTick(now)) return;
  if (!cfg.acts || actRunning()) return;
  if (now < nextRoll) return;
  nextRoll = now + 60000;
  if (asleep || portalActive || scene != SC_FACE || mode != MODE_FACE) return;
  if (attention == AT_NIGHT || attention == AT_CLOCK || inQuiet()) return;
  if (now < reactionUntil || now - lastInteraction < 20000) return;   // not while you're playing with it
  if (lastMusic && now - lastMusic < 20UL * 60000UL) return;           // at least 20 min apart
  if (skyLastEnd() && now - skyLastEnd() < 5UL * 60000UL) return;      // not right after the sky act
  float perHour = busyTime() ? cfg.busy_ph : cfg.music_ph;
  float chance = perHour / 60.0f * moodFactor() * weatherFactor() * userMoodFactor();
  if (random(10000) < (long)(chance * 10000)) actStartMusic(now);
}

bool actMusicHold() { return act == ACT_MUSIC && musicHold; }

int actProgress() {
  if (skyRunning()) return skyProgress();
  if (moodActRunning()) return moodActProgress();
  if (catRunning()) return catProgress();
  if (act != ACT_MUSIC || musicHold) return -1;
  uint32_t t = millis() - actT0, end = phaseEnd[P_COUNT - 1];
  return end ? (int)min(100UL, (unsigned long)t * 100UL / end) : -1;
}

void actStatus() {
  Serial.printf("act: %s, acts %s, music %ld/h (busy %ld/h, %ld-%ld h + evening), %ld s\n",
                ACT_NAMES[act], cfg.acts ? "on" : "off", (long)cfg.music_ph, (long)cfg.busy_ph,
                (long)cfg.busy_on, (long)cfg.busy_off, (long)cfg.music_s);
}

const char* actName() { return bedRunning() ? bedName() : skyRunning() ? "sky" : moodActRunning() ? moodActName() : catRunning() ? "cat" : ACT_NAMES[act]; }
