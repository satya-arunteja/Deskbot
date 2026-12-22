// bed.cpp - going to bed.
// A yawn, the hand pulls a bed out of the hidden right corner, the face lies down on the pillow,
// the hand pulls the blanket up, Zzz. A touch wakes it: eyes open, blanket off, sit up, stretch,
// the bed slides away. At night a single tap only makes it peek sleepily; a second tap gets it up.
//   naps:     nap_on..nap_off (13-15 h) when untouched 10 min and sleepy or bored, once a day, nap_min long
//   bedtime:  from bed_time (22:30) until night_off (07:00) when untouched 2 min; screen off after bed_dark min
//   Sleep button / 2.5 s hold: the same bed, screen off 15 s after it settles
#include "deskbot.h"

enum BPh { B_YAWN, B_REACH, B_PULL, B_GO, B_BLANKET, B_SETTLE, B_SLEEP, B_WAKE, B_THROW, B_RISE, B_AWAY, B_STRETCH, B_COUNT };
static const uint16_t BDUR[B_COUNT] = { 1900, 800, 1500, 1500, 1400, 900, 0, 900, 600, 1200, 1000, 1900 };
static const char* const BED_NAMES[] = { "nap", "bed", "bed" };

static bool running = false;
static BedKind kind = BED_NAP;
static uint8_t ph = 0;
static uint32_t phT0 = 0, sleptAt = 0, peekUntil = 0, lastEnd = 0, nextCheck = 0, napDay = 0;
static bool wakePending = false, darkened = false;
static Greeting pendingGreet = GREET_NONE;

// where things end up
static const float HEAD_X = 34, HEAD_Y = 31, HEAD_S = 0.42f;   // face on the pillow
static const float BLANKET_L = 53;                              // blanket's left edge when tucked in

static float smooth(float p) { p = clamp01(p); return p * p * (3 - 2 * p); }


static void go(uint8_t p, uint32_t now) { ph = p; phT0 = now; }

static uint32_t dayKey() {
  struct tm ti;
  return nowTm(ti) ? (ti.tm_year + 1900) * 10000UL + (ti.tm_mon + 1) * 100UL + ti.tm_mday : 0;
}
static bool bedtimeNow() {
  struct tm ti;
  if (!nowTm(ti)) return false;
  int hm = ti.tm_hour * 100 + ti.tm_min, off = cfg.night_off * 100;
  return cfg.bed_time > off ? (hm >= cfg.bed_time || hm < off) : (hm >= cfg.bed_time && hm < off);
}

static void screenOn() {
  if (asleep) { asleep = false; u8g2.setPowerSave(0); }
  darkened = false;
}

// ---------------- Public ----------------
bool bedRunning() { return running; }
const char* bedName() { return BED_NAMES[kind]; }

void bedStart(BedKind k) {
  if (running) return;
  uint32_t now = millis();
  actStop(); stopSlideshow();
  if (scene != SC_FACE) goScene(SC_FACE);
  mode = MODE_FACE;
  running = true; kind = k; wakePending = false; darkened = false; pendingGreet = GREET_NONE; peekUntil = 0;
  go(B_YAWN, now);
  if (k == BED_NAP) napDay = dayKey();
  Serial.printf("bed: going to %s\n", k == BED_NAP ? "nap" : "bed");
}

static void startWake(uint32_t now) {
  screenOn();
  peekUntil = 0;
  go(B_WAKE, now);
  Serial.println("bed: waking up");
}

void bedWakeNow() {
  if (!running) return;
  if (ph < B_SLEEP) wakePending = true;
  else if (ph == B_SLEEP) startWake(millis());
}

void bedTouch(uint32_t now, Greeting g) {
  if (!running) return;
  if (g == GREET_MORNING || g == GREET_WELCOME) pendingGreet = g;
  if (ph < B_SLEEP) { wakePending = true; return; }          // let it finish lying down, then get up
  if (ph != B_SLEEP) return;
  bool wasDark = darkened;
  screenOn();
  if (kind == BED_NIGHT && inQuiet() && now >= peekUntil && pendingGreet == GREET_NONE) {
    peekUntil = now + 4000;                                   // night: just a sleepy peek
    if (wasDark) sleptAt = now;                               // dark again after bed_dark minutes
    Serial.println("bed: sleepy peek");
    return;
  }
  startWake(now);
}

uint8_t bedBrightness() {
  if (!running || ph < B_SETTLE || ph > B_SLEEP) return 0;
  if (millis() < peekUntil) return cfg.bright_idle;
  return kind == BED_NAP ? cfg.bright_clock : cfg.bright_night;
}

// ---------------- Pose for each moment ----------------
struct BedPose {
  float bedX;                 // bed offset (0 = in place, 130 = hidden right)
  float blanketL;             // blanket left edge (>= 128 = not shown)
  bool hand; float hx, hy;
  float offX, offY, scale;    // face
  ExprId expr; float lookX, lookY;
  bool zzz;
};

static void pose(uint32_t now, BedPose& o) {
  uint32_t t = now - phT0;
  float p = BDUR[ph] ? clamp01(t / (float)BDUR[ph]) : 0;
  o = { 130, 140, false, 0, 0, 0, 0, 1, E_SLEEPY, 0, 0, false };
  switch (ph) {
    case B_YAWN:                                              // big yawn (mouth + paw, from mouth.cpp)
      o.expr = E_YAWN;
      break;
    case B_REACH:                                             // hand slips into the corner
      o.hand = true; o.hx = lerpf(118, 142, p * p); o.hy = lerpf(80, 46, smooth(p));
      o.expr = E_DROWSY; o.lookX = 7 * smooth(p);
      break;
    case B_PULL:                                              // ...and pulls the bed out
      o.bedX = lerpf(130, 0, smooth(p));
      o.hand = true; o.hx = o.bedX + 128; o.hy = 46;
      o.expr = E_DROWSY; o.lookX = 7 - 4 * p;
      break;
    case B_GO: {                                              // lies down on the pillow
      float q = smooth(p);
      o.bedX = 0;
      if (p < 0.35f) { o.hand = true; o.hx = 128; o.hy = lerpf(46, 80, p / 0.35f); }
      o.offX = (HEAD_X - 64) * q; o.offY = (HEAD_Y - 32) * q - 5 * sinf(PI * q);   // small hop
      o.scale = lerpf(1, HEAD_S, q);
      o.expr = E_DROWSY; o.lookX = -4 * (1 - q);
      break;
    }
    case B_BLANKET:                                           // hand pulls the blanket up
      o.bedX = 0; o.offX = HEAD_X - 64; o.offY = HEAD_Y - 32; o.scale = HEAD_S;
      o.blanketL = lerpf(140, BLANKET_L, smooth(p));
      o.hand = true; o.hx = o.blanketL + 1; o.hy = 44;
      o.expr = E_DROWSY;
      break;
    case B_SETTLE:
      o.bedX = 0; o.offX = HEAD_X - 64; o.offY = HEAD_Y - 32; o.scale = HEAD_S; o.blanketL = BLANKET_L;
      o.hand = p < 0.5f; o.hx = BLANKET_L + 1; o.hy = lerpf(44, 80, p * 2);
      o.expr = p < 0.5f ? E_DROWSY : E_SLEEPING;
      break;
    case B_SLEEP:
      o.bedX = 0; o.offX = HEAD_X - 64; o.offY = HEAD_Y - 32; o.scale = HEAD_S; o.blanketL = BLANKET_L;
      o.expr = now < peekUntil ? E_DROWSY : E_SLEEPING;
      o.zzz = now >= peekUntil;
      break;
    case B_WAKE:                                              // eyes open, a little wriggle
      o.bedX = 0; o.offX = HEAD_X - 64; o.offY = HEAD_Y - 32; o.scale = HEAD_S;
      o.blanketL = BLANKET_L + 2 * sinf(t * 0.03f);
      o.expr = p < 0.4f ? E_DROWSY : E_SURPRISED;
      break;
    case B_THROW:                                             // blanket off
      o.bedX = 0; o.offX = HEAD_X - 64; o.offY = HEAD_Y - 32; o.scale = HEAD_S;
      o.blanketL = lerpf(BLANKET_L, 150, p * p);
      o.expr = E_HAPPY;
      break;
    case B_RISE: {                                            // sits up, back to full size
      float q = smooth(p);
      o.bedX = 0;
      o.offX = (HEAD_X - 64) * (1 - q); o.offY = (HEAD_Y - 32) * (1 - q) - 4 * sinf(PI * q);
      o.scale = lerpf(HEAD_S, 1, q);
      o.expr = E_CALM;
      break;
    }
    case B_AWAY:                                              // bed slides back into the corner
      o.bedX = lerpf(0, 130, p * p); o.expr = E_CALM; o.lookX = 6 * p;
      break;
    case B_STRETCH:                                           // big stretch + yawn (mouth.cpp), then happy
      o.expr = p < 0.8f ? E_YAWN : E_HAPPY;
      break;
  }
}

static void advance(uint32_t now) {
  if (!running) return;
  if (ph == B_SLEEP) {
    if (wakePending) { wakePending = false; if (now - phT0 > 1500) startWake(now); return; }
    if (kind == BED_NAP && now - sleptAt >= (uint32_t)cfg.nap_min * 60000UL) { startWake(now); return; }
    if (kind == BED_NIGHT) {
      struct tm ti;
      if (nowTm(ti) && !bedtimeNow()) {                       // morning
        if (darkened) { screenOn(); Serial.println("bed: morning, screen on"); }
        if (ti.tm_hour >= cfg.night_off + 1) startWake(now);  // gets up by itself an hour later
      }
    }
    uint32_t darkAfter = kind == BED_NOW ? 15000UL : kind == BED_NIGHT && cfg.bed_dark ? (uint32_t)cfg.bed_dark * 60000UL : 0;
    if (darkAfter && !darkened && now >= peekUntil && now - sleptAt >= darkAfter &&
        !(kind == BED_NIGHT && !bedtimeNow())) {
      darkened = true; brainSave(); asleep = true; u8g2.setPowerSave(1);
      Serial.println("bed: screen off (touch to wake)");
    }
    return;
  }
  if (now - phT0 < BDUR[ph]) return;
  if (ph + 1 == B_SLEEP) { go(B_SLEEP, now); sleptAt = now; Serial.println("bed: asleep, Zzz"); return; }
  if (ph + 1 >= B_COUNT) {
    running = false; faceOffX = faceOffY = 0; faceScale = 1; lastEnd = now;
    lastInteraction = now;
    Serial.println("bed: up");
    if (pendingGreet == GREET_MORNING || pendingGreet == GREET_WELCOME) {
      hiText = pendingGreet == GREET_MORNING ? "Morning!" : "Hey!";
      goScene(SC_HI);
    }
    pendingGreet = GREET_NONE;
    return;
  }
  go(ph + 1, now);
}

bool bedFace(uint32_t now, ExprId& want, uint16_t& fx) {
  if (!running) return false;
  advance(now);
  if (!running) return false;
  BedPose o; pose(now, o);
  want = o.expr; fx = 0;
  faceOffX = o.offX; faceOffY = o.offY; faceScale = o.scale;
  glanceTX = o.lookX; glanceTY = o.lookY;
  return true;
}

// ---------------- Drawing ----------------
static void drawBed(int ox, float blanketL, float breath) {
  if (ox >= 128) return;
  fillRRect(ox + 16, 54, 4, 10, 1);                           // legs
  fillRRect(ox + 115, 54, 4, 10, 1);
  fillRRect(ox + 7, 29, 6, 31, 3);                            // headboard
  fillRRect(ox + 120, 41, 5, 19, 2);                          // footboard
  fillRRect(ox + 11, 47, 113, 8, 3);                          // mattress
  u8g2.setDrawColor(0); fillRRect(ox + 16, 37, 32, 12, 6);    // pillow, with a dark rim
  u8g2.setDrawColor(1); fillRRect(ox + 17, 38, 30, 10, 5);
  if (blanketL < 127) {
    int L = (int)lroundf(blanketL) + ox, top = 40 - (int)lroundf(breath);
    u8g2.setDrawColor(0); fillRRect(L - 2, top - 2, 126 + ox - L + 4, 56 - top + 2, 6);
    u8g2.setDrawColor(1); fillRRect(L, top, 124 + ox - L, 56 - top, 5);
    u8g2.setDrawColor(0);
    for (int x = L + 3; x < ox + 121; x++) clipPx(x, top + 3);   // fold line
    for (int x = L + 7; x < ox + 120; x += 8) { clipPx(x, top + 8); clipPx(x + 1, top + 8); clipPx(x + 4, top + 11); }
    u8g2.setDrawColor(1);
  }
}

static void drawZzz(uint32_t now) {
  for (int i = 0; i < 3; i++) {
    float q = fmodf(now / 2400.0f + i / 3.0f, 1.0f);
    int x = (int)(HEAD_X + 16 + q * 14), y = (int)(HEAD_Y - 6 - q * 18);
    if (y < 2) continue;
    drawZ(x, y, 2 + (int)(q * 3));
  }
}

void bedDraw(uint32_t now) {
  if (!running) return;
  BedPose o; pose(now, o);
  float breath = (ph == B_SLEEP) ? (sinf(now * 0.0021f) > 0 ? 1 : 0) : 0;
  drawBed((int)lroundf(o.bedX), o.blanketL, breath);
  if (o.bedX < 127) drawEyes(blinkScale(now), now);         // the bed was drawn over the face: eyes on top again
  if (o.zzz) drawZzz(now);
  if (o.hand) drawMitten((int)lroundf(o.hx), (int)lroundf(o.hy), -1);
}

// ---------------- When to go to bed ----------------
void bedTick(uint32_t now) {
  if (running) { advance(now); return; }
  if (now < nextCheck) return;
  nextCheck = now + 30000;
  if (asleep || portalActive || scene != SC_FACE || mode != MODE_FACE || actRunning()) return;
  uint32_t idle = now - lastInteraction;
  if (lastEnd && now - lastEnd < 5UL * 60000UL) return;                     // just got up
  if (bedtimeNow() && idle >= 2UL * 60000UL) { bedStart(BED_NIGHT); return; }
  struct tm ti;
  if (nowTm(ti) && inHourWindow(ti.tm_hour, cfg.nap_on, cfg.nap_off) && idle >= 10UL * 60000UL &&
      (mood == SLEEPY || mood == BORED) && napDay != dayKey()) {
    bedStart(BED_NAP);
  }
}
