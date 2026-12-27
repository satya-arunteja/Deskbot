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
static const float HEAD_X = 27, HEAD_Y = 33, HEAD_S = 0.30f;   // the face, small, on the pillow
static const float BLANKET_L = 42;                              // blanket's left edge when tucked in (under the chin)

static const float REST_X = 50, REST_Y = 41;                   // hand resting on the blanket
static float smooth(float p) { p = clamp01(p); return p * p * (3 - 2 * p); }


static void go(uint8_t p, uint32_t now) { ph = p; phT0 = now; }

static uint32_t dayKey() {
  struct tm ti;
  return nowTm(ti) ? (ti.tm_year + 1900) * 10000UL + (ti.tm_mon + 1) * 100UL + ti.tm_mday : 0;
}
static bool bedtimeNow() {
  struct tm ti;
  if (!nowTm(ti)) return false;
  int hm = ti.tm_hour * 100 + ti.tm_min, off = cfg.night_off * 100, bt = bedTimeHM();   // learned or set
  return bt > off ? (hm >= bt || hm < off) : (hm >= bt && hm < off);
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

// readable while it gets into bed or up again (even at night); dim once it's asleep
uint8_t bedBrightness() {
  if (!running) return 0;
  if (ph != B_SLEEP || millis() < peekUntil) return max(cfg.bright_idle, (int32_t)60);
  return kind == BED_NAP ? cfg.bright_clock : max(cfg.bright_night, (int32_t)4);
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
    case B_SETTLE:                                            // hand comes to rest on the blanket
      o.bedX = 0; o.offX = HEAD_X - 64; o.offY = HEAD_Y - 32; o.scale = HEAD_S; o.blanketL = BLANKET_L;
      o.hand = true; o.hx = lerpf(BLANKET_L + 1, REST_X, smooth(p)); o.hy = lerpf(44, REST_Y, smooth(p));
      o.expr = p < 0.5f ? E_DROWSY : E_SLEEPING;
      break;
    case B_SLEEP:
      o.bedX = 0; o.offX = HEAD_X - 64; o.offY = HEAD_Y - 32; o.scale = HEAD_S; o.blanketL = BLANKET_L;
      o.hand = true; o.hx = REST_X; o.hy = REST_Y;
      o.expr = now < peekUntil ? E_DROWSY : E_SLEEPING;
      o.zzz = now >= peekUntil;
      break;
    case B_WAKE:                                              // eyes open, a little wriggle
      o.bedX = 0; o.offX = HEAD_X - 64; o.offY = HEAD_Y - 32; o.scale = HEAD_S;
      o.blanketL = BLANKET_L + 2 * sinf(t * 0.03f);
      o.hand = true; o.hx = REST_X; o.hy = REST_Y - 2 * fabsf(sinf(t * 0.03f));
      o.expr = p < 0.4f ? E_DROWSY : E_SURPRISED;
      break;
    case B_THROW:                                             // the hand throws the blanket off
      o.bedX = 0; o.offX = HEAD_X - 64; o.offY = HEAD_Y - 32; o.scale = HEAD_S;
      o.blanketL = lerpf(BLANKET_L, 150, p * p);
      o.hand = p < 0.5f; o.hx = lerpf(REST_X, 90, p * 2); o.hy = REST_Y - 6 * sinf(PI * p * 2);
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
  if (ph == B_SLEEP && now < peekUntil) eyeOpenTL = 0.08f;       // night peek: one eye only
  faceOffX = o.offX; faceOffY = o.offY; faceScale = o.scale;
  glanceTX = o.lookX; glanceTY = o.lookY;
  return true;
}

// ---------------- Drawing (line art: outlines on black, like a night-time sketch) ----------------
static void frameRR(int x, int y, int w, int h, int r) {       // 1 px rounded outline with a dark inside
  fillRRect(x, y, w, h, r);
  u8g2.setDrawColor(0); fillRRect(x + 1, y + 1, w - 2, h - 2, max(0, r - 1)); u8g2.setDrawColor(1);
}

static bool nightSky() {
  if (kind == BED_NAP) return false;
  struct tm ti;
  if (!nowTm(ti)) return kind == BED_NIGHT;
  return kind == BED_NIGHT || ti.tm_hour >= 19 || ti.tm_hour < cfg.night_off;
}

static void drawSky(uint32_t now) {
  fillDisc(106, 12, 8);                                          // crescent moon
  u8g2.setDrawColor(0); fillDisc(110, 9, 7); u8g2.setDrawColor(1);
  static const int8_t SX[] = { 76, 90, 122, 96, 68, 120 }, SY[] = { 7, 17, 25, 3, 21, 6 };
  for (int i = 0; i < 6; i++) {                                  // stars twinkle on their own beat
    bool big = ((now / 700) + i * 3) % 5 != 0;
    int x = SX[i], y = SY[i];
    clipPx(x, y);
    if (big) { clipPx(x - 1, y); clipPx(x + 1, y); clipPx(x, y - 1); clipPx(x, y + 1); }
  }
}

// blanket: flat under the chin, a soft rise over the body, down to the feet
static void drawBlanket(int ox, float L, float breath) {
  if (L >= 127) return;
  int x0 = (int)lroundf(L) + ox, x1 = ox + 117, base = 54;
  int span = max(1, x1 - x0);
  int top[128];
  for (int x = 0; x < 128; x++) top[x] = 99;
  for (int x = max(0, x0); x <= min(127, x1); x++) {
    float q = (x - x0) / (float)span;
    float body = 41 - 7 * sinf(PI * fminf(1, q * 1.25f)) - breath;   // shoulder rise
    if (q > 0.8f) body += (q - 0.8f) / 0.2f * 6;                    // down toward the feet
    top[x] = (int)lroundf(body);
  }
  u8g2.setDrawColor(0);
  for (int x = max(0, x0); x <= min(127, x1); x++) clipLine(x, top[x], x, base);
  u8g2.setDrawColor(1);
  for (int x = max(0, x0); x < min(127, x1); x++) clipLine(x, top[x], x + 1, top[x + 1] < 99 ? top[x + 1] : top[x]);
  if (x0 >= 0 && x0 < 128) clipLine(x0, top[x0], x0, base);        // edge under the chin
  if (x1 >= 0 && x1 < 128) clipLine(x1, top[x1], x1, base);
  for (int x = x0 + span * 45 / 100; x < x0 + span * 80 / 100; x++) clipPx(x, base - 3);   // fold line
}

static void drawBed(int ox, float blanketL, float breath) {
  if (ox >= 128) return;
  clipLine(max(0, ox - 128), 63, 127, 63);                        // floor (comes in with the bed)
  frameRR(ox + 5, 32, 7, 31, 3);                                 // headboard post
  frameRR(ox + 116, 42, 7, 21, 3);                               // foot post
  frameRR(ox + 11, 46, 106, 9, 2);                               // mattress
  clipLine(ox + 11, 58, ox + 116, 58);                           // bed frame
  frameRR(ox + 13, 38, 26, 9, 4);                                // pillow
  drawBlanket(ox, blanketL, breath);
}

static void drawZzz(uint32_t now) {
  for (int i = 0; i < 3; i++) {
    float q = fmodf(now / 2600.0f + i / 3.0f, 1.0f);
    int x = (int)(HEAD_X + 12 + q * 16), y = (int)(HEAD_Y - 10 - q * 16);
    if (y < 3) continue;
    drawZ(x, y, 2 + (int)(q * 4));
  }
}

void bedDraw(uint32_t now) {
  if (!running) return;
  BedPose o; pose(now, o);
  float breath = (ph == B_SLEEP) ? 0.5f + 0.5f * sinf(now * 0.0021f) : 0;
  int ox = (int)lroundf(o.bedX);
  if (nightSky() && ph >= B_GO && ph <= B_THROW) drawSky(now);
  drawBed(ox, o.blanketL, breath);
  // the bot's own rounded face outline shrinks with it onto the pillow, eyes inside
  if (o.scale < 0.97f) {
    float cx = 64 + o.offX, cy = 32 + o.offY;
    int w = (int)lroundf(86 * o.scale + 2), h = (int)lroundf(44 * o.scale + 4);
    frameRR((int)lroundf(cx - w / 2.0f), (int)lroundf(cy - h / 2.0f), w, h, max(3, h / 3));
  }
  if (ox < 127 || o.scale < 0.97f) drawEyes(blinkScale(now), now);   // eyes on top of the bed and the outline
  if (o.zzz) drawZzz(now);
  if (o.hand) {
    bool resting = ph >= B_SETTLE && ph <= B_WAKE;
    if (resting) drawMittenSz((int)lroundf(o.hx), (int)lroundf(o.hy), -1, 11, 11);
    else drawMitten((int)lroundf(o.hx), (int)lroundf(o.hy), -1);
  }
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
