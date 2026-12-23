// sky.cpp - the sky act: the bot looks up at the weather we fetch.
// The face shrinks a little and moves down, the sky lowers into the top of the screen, the eyes
// follow what moves, something happens, and the sky lifts away again (~16-20 s).
//   clear  : sun with turning rays; one cloud drifts over it (pout), the sun peeks out again (joy)
//   cloudy : clouds in three depths (far = small and slow, near = big and fast); the sun (or moon) peeks out
//   rain   : clouds, rain falls on the face (blink, pout), the hand brings an umbrella, drops splash on it
//   storm  : dark cloud, lightning flash, thunder shakes the face (shocked), then scared
//   fog    : mist drifts across the face (squint), the hand wipes it away (happy)
//   hot    : big sun, heat shimmer, sweat drop (sigh), the hand fans the face
//   night  : moon and twinkling stars, a shooting star (the eyes chase it)
// When: sky_ph times per hour at random (30 min apart), and soon after the weather changes to or
// from rain. A touch ends it early. Command: act sky [clear|cloudy|rain|storm|fog|hot|night]
#include "deskbot.h"

enum SkyKind : uint8_t { SK_CLEAR, SK_CLOUDY, SK_RAIN, SK_STORM, SK_FOG, SK_HOT, SK_NIGHT, SK_COUNT };
static const char* const SKY_NAMES[SK_COUNT] = { "clear", "cloudy", "rain", "storm", "fog", "hot", "night" };
static const uint16_t SKY_LEN[SK_COUNT] = { 18000, 18000, 20000, 17000, 16000, 16000, 16000 };
static const uint16_t IN_MS = 1500, OUT_MS = 2000;

static bool running = false;
static SkyKind kind = SK_CLEAR;
static uint32_t t0 = 0, lastEnd = 0, nextRoll = 0, pendingAt = 0, seenFetch = 0;
static uint8_t seenKind = 255;
static bool dayNow = true;                           // sun or moon, decided at the start

static float smooth(float p) { p = clamp01(p); return p * p * (3 - 2 * p); }
static uint32_t len() { return SKY_LEN[kind]; }

// 0 -> 1 while the sky comes in, 1 while it's there, 1 -> 0 while it leaves
static float skyIn(uint32_t t) {
  if (t < IN_MS) return smooth((float)t / IN_MS);
  if (t + OUT_MS > len()) return smooth((float)(len() - t) / OUT_MS);
  return 1;
}

static SkyKind kindFromWeather() {
  struct tm ti;
  bool day = weather.valid ? weather.isDay : !isEvening() && (!nowTm(ti) || ti.tm_hour * 60 + ti.tm_min >= sunriseMinutes());
  if (!weather.valid) return day ? SK_CLEAR : SK_NIGHT;
  switch (weather.cat) {
    case W_RAIN:  return SK_RAIN;
    case W_STORM: return SK_STORM;
    case W_FOG:   return SK_FOG;
    case W_CLEAR: return !day ? SK_NIGHT : weather.tempC >= 35 ? SK_HOT : SK_CLEAR;
    default:      return SK_CLOUDY;                 // cloudy, snow
  }
}

// ---------------- Drawing helpers ----------------
// a cloud: three puffs on a flat base; white outline, dark inside, so it hides what's behind it
static void cloudShape(int cx, int cy, float s, int grow) {
  int r1 = (int)(5 * s) + grow, r2 = (int)(7 * s) + grow, r3 = (int)(4 * s) + grow;
  fillDisc(cx - (int)(7 * s), cy + (int)(1 * s), r1);
  fillDisc(cx, cy - (int)(2 * s), r2);
  fillDisc(cx + (int)(8 * s), cy + (int)(2 * s), r3);
  int bw = (int)(22 * s) + 2 * grow, bh = (int)(5 * s) + grow;
  fillRRect(cx - (int)(11 * s) - grow, cy + (int)(2 * s), bw, bh, max(1, bh / 2));
}
static bool inCloud(int x, int y, int cx, int cy, float s, int grow) {   // same shape as cloudShape
  auto inD = [&](int dx, int dy, int r) { int u = x - dx, v = y - dy; return u * u + v * v <= r * r; };
  if (inD(cx - (int)(7 * s), cy + (int)(1 * s), (int)(5 * s) + grow)) return true;
  if (inD(cx, cy - (int)(2 * s), (int)(7 * s) + grow)) return true;
  if (inD(cx + (int)(8 * s), cy + (int)(2 * s), (int)(4 * s) + grow)) return true;
  int x0 = cx - (int)(11 * s) - grow, y0 = cy + (int)(2 * s);
  return x >= x0 + 1 && x < x0 + (int)(22 * s) + 2 * grow - 1 && y >= y0 && y < y0 + (int)(5 * s) + grow;
}
static void drawCloud(int cx, int cy, float s, bool dark) {
  cloudShape(cx, cy, s, 0);
  u8g2.setDrawColor(0); cloudShape(cx, cy, s, -1); u8g2.setDrawColor(1);
  if (!dark) return;
  for (int y = cy - (int)(10 * s); y <= cy + (int)(8 * s); y += 2)      // rain cloud: shaded with dots
    for (int x = cx - (int)(12 * s) + (y & 2); x <= cx + (int)(13 * s); x += 4)
      if (inCloud(x, y, cx, cy, s, -3)) clipPx(x, y);
}

static void drawSun(int cx, int cy, int r, uint32_t now, float rayLen) {
  fillDisc(cx, cy, r);
  u8g2.setDrawColor(0); fillDisc(cx, cy, r - 1); u8g2.setDrawColor(1);
  fillDisc(cx, cy, max(1, r - 3));
  float spin = (now % 12000) / 12000.0f * TWO_PI;
  for (int i = 0; i < 8; i++) {
    float a = spin + i * (TWO_PI / 8);
    float r0 = r + 2, r1 = r + 2 + rayLen;
    clipLine(cx + (int)lroundf(r0 * cosf(a)), cy + (int)lroundf(r0 * sinf(a)),
             cx + (int)lroundf(r1 * cosf(a)), cy + (int)lroundf(r1 * sinf(a)));
  }
}

static void drawMoon(int cx, int cy) {
  fillDisc(cx, cy, 7);
  u8g2.setDrawColor(0); fillDisc(cx + 4, cy - 3, 6); u8g2.setDrawColor(1);
}

static void drawStars(uint32_t now, int dy) {
  static const int8_t SX[] = { 8, 22, 37, 52, 70, 84, 96, 120, 30, 62 }, SY[] = { 5, 14, 4, 11, 3, 15, 6, 19, 20, 18 };
  for (int i = 0; i < 10; i++) {
    int x = SX[i], y = SY[i] + dy;
    bool big = ((now / 650) + i * 3) % 6 != 0;
    clipPx(x, y);
    if (big && i % 3 == 0) { clipPx(x - 1, y); clipPx(x + 1, y); clipPx(x, y - 1); clipPx(x, y + 1); }
  }
}

// cloud layers: x drifts left and wraps; far clouds are small and slow, near ones big and fast
struct CloudDef { int16_t x0; int8_t y; uint8_t s10; uint8_t speed; };   // speed in px per 10 s
static const CloudDef CLOUDS[] = {
  { 20, 6, 5, 25 }, { 95, 4, 5, 25 },               // far
  { 60, 9, 7, 55 }, { 150, 11, 7, 55 },             // middle
  { 120, 13, 10, 100 },                             // near (the one the eyes follow)
};
static const int CLOUD_COUNT = sizeof(CLOUDS) / sizeof(CLOUDS[0]);
static int cloudX(const CloudDef& c, uint32_t t) {
  const int span = 128 + 60;
  int x = c.x0 - (int)((uint32_t)c.speed * t / 10000UL);
  x = ((x + 30) % span + span) % span - 30;
  return x;
}

// rain from the clouds; stops (with a splash) on the umbrella when it's open
static void drawRain(uint32_t t, int dy, int top, bool umb, int ucx, int ucy, int urx, int ury, int count) {
  for (int i = 0; i < count; i++) {
    int x = (i * 37 + 11) % 128;
    int y = top + dy + (int)((t * 9 / 100 + i * 23) % (64 - top + 8)) - 4;
    int stopY = 70;
    if (umb && abs(x - ucx) < urx) {
      float q = (float)(x - ucx) / urx;
      stopY = ucy - (int)(ury * sqrtf(1 - q * q));
    }
    if (y + 3 < stopY) { clipLine(x, y, x - 1, y + 3); continue; }
    if (umb && y - stopY < 4 && stopY < 70) { clipPx(x - 2, stopY - 1); clipPx(x + 2, stopY - 2); }
  }
}

// umbrella: canopy (upper half of an ellipse with ribs), handle down to the hand
static void drawUmbrella(int cx, int cy, int rx, int ry, int handY) {
  u8g2.setDrawColor(0);
  for (int y = cy - ry; y <= cy; y++) {              // clear behind the canopy
    float q = (float)(cy - y) / ry;
    int hw = (int)(rx * sqrtf(max(0.0f, 1 - q * q)));
    clipSpan(cx - hw, cx + hw, y);
  }
  u8g2.setDrawColor(1);
  for (int y = cy - ry; y <= cy; y++) {              // outline
    float q = (float)(cy - y) / ry;
    int hw = (int)(rx * sqrtf(max(0.0f, 1 - q * q)));
    clipPx(cx - hw, y); clipPx(cx + hw, y);
    if (y == cy - ry) clipSpan(cx - hw, cx + hw, y);
  }
  for (int x = cx - rx; x <= cx + rx; x++) {         // top edge, pixel by pixel along the curve
    float q = (float)(x - cx) / rx;
    clipPx(x, cy - (int)(ry * sqrtf(max(0.0f, 1 - q * q))));
  }
  int seg = max(1, rx / 2);                          // scalloped bottom edge
  for (int k = -2; k < 2; k++) {
    int x0 = cx + k * seg;
    for (int x = x0; x <= x0 + seg; x++) {
      float q = ((x - x0) - seg / 2.0f) / (seg / 2.0f);
      clipPx(x, cy - (int)(2 * sqrtf(max(0.0f, 1 - q * q))) + 1);
    }
    clipLine(cx, cy - ry, x0, cy);                    // ribs
  }
  clipLine(cx + 2 * seg, cy, cx, cy - ry);
  clipPx(cx, cy - ry - 1); clipPx(cx, cy - ry - 2);  // tip
  clipLine(cx, cy, cx, handY);                        // handle
}

static void drawMist(uint32_t t, int clearX) {
  for (int row = 0; row < 6; row++) {
    int y = 28 + row * 5;
    int off = (int)((t / 120) % 64) * ((row & 1) ? 1 : -1);
    for (int x = 0; x < 128; x++) {
      if (x < clearX) continue;
      int u = ((x + off) % 64 + 64) % 64;
      if (u < 40 && ((x + row) & 1) == 0) clipPx(x, y + ((u / 8) & 1));
    }
  }
}

// ---------------- Public ----------------
bool skyRunning() { return running; }
const char* skyName() { return SKY_NAMES[kind]; }
uint32_t skyLastEnd() { return lastEnd; }
int skyProgress() { return running ? (int)min(100UL, (unsigned long)(millis() - t0) * 100UL / len()) : 0; }

static void startKind(SkyKind k, uint32_t now) {
  actStop();
  if (scene != SC_FACE) goScene(SC_FACE);
  mode = MODE_FACE;
  kind = k; t0 = now; running = true;
  dayNow = (k == SK_NIGHT) ? false : (weather.valid ? weather.isDay : !isEvening());
  if (k == SK_HOT || k == SK_CLEAR) dayNow = true;
  Serial.printf("act: sky (%s)\n", SKY_NAMES[k]);
}

void skyStart(const char* what, uint32_t now) {
  if (what && *what) {
    for (uint8_t i = 0; i < SK_COUNT; i++)
      if (!strcmp(what, SKY_NAMES[i])) { startKind((SkyKind)i, now); return; }
    Serial.println("sky kinds: clear cloudy rain storm fog hot night");
    return;
  }
  startKind(kindFromWeather(), now);
}

void skyStop() {
  if (!running) return;
  running = false; lastEnd = millis();
  faceOffX = faceOffY = 0; faceScale = 1;
}

void skyInterrupt(uint32_t now) {                    // a touch: let the sky leave now
  if (!running) return;
  uint32_t t = now - t0;
  if (t + OUT_MS < len()) t0 = now - (len() - OUT_MS);
}

// which expression, where to look, how the face sits
bool skyFace(uint32_t now, ExprId& want, uint16_t& fx) {
  if (!running) return false;
  uint32_t t = now - t0;
  if (t >= len()) { skyStop(); Serial.println("act: sky done"); return false; }
  float k = skyIn(t);
  float sink = (kind == SK_RAIN) ? 11 : 9, shrink = (kind == SK_RAIN) ? 0.28f : 0.22f;
  faceScale = 1 - shrink * k;
  faceOffY = sink * k;
  faceOffX = 0;
  fx = 0;
  glanceTY = -5 * k;
  glanceTX = 0;
  const CloudDef& nearC = CLOUDS[CLOUD_COUNT - 1];
  want = E_CURIOUS;
  switch (kind) {
    case SK_CLEAR: {
      int cx = 150 - (int)(t * 6 / 1000);             // the cloud heading for the sun
      glanceTX = constrain((cx - 64) / 5, -12, 12) * k;
      bool covered = abs(cx - 106) < 12;
      want = t < IN_MS ? E_CURIOUS : covered ? E_POUT : (cx < 94 ? E_JOY : E_HAPPY);
      if (cx < 80) want = E_HAPPY;
      break;
    }
    case SK_CLOUDY: {
      glanceTX = constrain((cloudX(nearC, t) - 64) / 5, -12, 12) * k;
      want = t < 10500 ? (t < 6000 ? E_CALM : E_THINKING) : E_JOY;
      if (t > 14500) want = E_HAPPY;
      break;
    }
    case SK_RAIN: {
      glanceTX = constrain((cloudX(nearC, t) - 64) / 6, -10, 10) * k;
      if (t < 4500) want = E_CURIOUS;
      else if (t < 5300) { want = E_SURPRISED; eyeOpenTL = eyeOpenTR = 0.1f; }   // a drop on the face: blink
      else if (t < 7500) want = E_POUT;
      else { want = E_CALM; glanceTX = 0; if (t > 11000) want = E_HAPPY; }
      break;
    }
    case SK_STORM: {
      glanceTX = constrain((cloudX(nearC, t) - 64) / 6, -10, 10) * k;
      want = t < 5000 ? E_SKEPTICAL : t < 9000 ? E_SHOCKED : t < 10500 ? E_SURPRISED : t < 14000 ? E_SCARED : E_CALM;
      // thunder shakes the face 0.7 s after each flash
      for (uint32_t f : { 5000u, 10500u }) if (t > f + 700 && t < f + 1400) faceOffX = ((t / 45) & 1) ? 2 : -2;
      break;
    }
    case SK_FOG: {
      want = t < 7500 ? E_SKEPTICAL : t < 9500 ? E_CURIOUS : E_HAPPY;
      glanceTY = -1 * k;
      if (t > 7500 && t < 9500) glanceTX = -10 + (int)((t - 7500) * 20 / 2000);   // watching the hand wipe
      break;
    }
    case SK_HOT: {
      glanceTX = 4 * k;
      want = t < 6000 ? E_SIGH : t < 13000 ? E_CALM : E_HAPPY;
      if (t > 3000 && t < 6000) want = E_DROWSY;
      break;
    }
    case SK_NIGHT: {
      want = E_CALM;
      for (uint32_t s : { 7000u, 11500u }) {          // shooting stars: the eyes chase them
        if (t >= s && t < s + 900) { want = E_SURPRISED; glanceTX = -10 + (int)((t - s) * 22 / 900); glanceTY = -6; }
        else if (t >= s + 900 && t < s + 3500) want = E_EXCITED;
      }
      break;
    }
    default: break;
  }
  if (t + OUT_MS > len()) { glanceTX *= k; }
  return true;
}

void skyDraw(uint32_t now) {
  if (!running) return;
  uint32_t t = now - t0;
  if (t >= len()) return;
  int dy = (int)lroundf(-26 * (1 - skyIn(t)));       // the whole sky lowers in and lifts away
  const CloudDef& nearC = CLOUDS[CLOUD_COUNT - 1];
  switch (kind) {
    case SK_CLEAR: {
      drawSun(106, 10 + dy, 5, now, 3);
      drawCloud(150 - (int)(t * 6 / 1000), 11 + dy, 0.8f, false);
      break;
    }
    case SK_CLOUDY: {
      if (t > 9500) {                                  // the sun (or moon) rises from behind the clouds
        float p = smooth((t - 9500) / 2500.0f);
        int y = 22 - (int)(14 * p) + dy;
        if (dayNow) drawSun(100, y, 5, now, 3 * p); else drawMoon(100, y);
      }
      for (int i = 0; i < CLOUD_COUNT; i++) {
        const CloudDef& c = CLOUDS[i];
        // after the sun comes out, the near clouds hurry off
        uint32_t tt = (t > 10000 && i >= 2) ? t + (t - 10000) * 2 : t;
        drawCloud(cloudX(c, tt), c.y + dy, c.s10 / 10.0f, false);
      }
      break;
    }
    case SK_RAIN:
    case SK_STORM: {
      bool storm = kind == SK_STORM;
      for (int i = 0; i < CLOUD_COUNT; i++) {
        const CloudDef& c = CLOUDS[i];
        drawCloud(cloudX(c, t), c.y + dy, c.s10 / 10.0f, i == CLOUD_COUNT - 1 || (storm && i >= 2));
      }
      // umbrella (rain only): the hand brings it up at 7.5 s, it opens, it goes away with the sky
      bool umb = false; int ucx = 64, ucy = 30, urx = 6, ury = 10, handY = 80;
      if (!storm && t > 7500) {
        float up = smooth(((int32_t)t - 7500) / 1200.0f), open = smooth(((int32_t)t - 8700) / 600.0f);
        float down = smooth(((int32_t)t - (int32_t)(len() - OUT_MS - 1000)) / 1000.0f);   // closes and goes, then the sky leaves
        float shut = smooth(down * 2), away = smooth(down * 2 - 1);       // fold it first, then take it down
        ucy = 30 + (int)(40 * (1 - up)) + (int)(50 * away);
        urx = 6 + (int)(32 * open * (1 - shut));
        ury = 3 + (int)(7 * open * (1 - shut));
        handY = ucy + 24;
        umb = open > 0.5f && shut < 0.5f;
      }
      if (t > IN_MS) drawRain(t, dy, 16, umb, ucx, ucy, urx, ury, storm ? 18 : 14);
      if (!storm && t > 7500) {
        drawUmbrella(ucx, ucy, urx, ury, handY - 6);
        drawMittenSz(ucx + 1, handY, -1, 14, 16);
      }
      if (storm) {
        for (uint32_t f : { 5000u, 10500u }) {
          if (t >= f && t < f + 180) {                 // lightning from the near cloud
            int x = cloudX(nearC, f) + 2, y = nearC.y + 7 + dy;
            clipLine(x, y, x - 5, y + 9); clipLine(x - 5, y + 9, x + 1, y + 9);
            clipLine(x + 1, y + 9, x - 6, y + 22);
            if (t < f + 70) { u8g2.setDrawColor(2); u8g2.drawBox(0, 0, 128, 64); u8g2.setDrawColor(1); }
          }
        }
      }
      break;
    }
    case SK_FOG: {
      drawSun(104, 9 + dy, 4, now, 1);                // a pale sun behind the fog
      int clearX = -1;
      if (t > 7500) clearX = (int)min(140.0f, (t - 7500) * 140.0f / 2000.0f);
      if (t + OUT_MS < len() || clearX < 0) drawMist(t, clearX < 0 ? 0 : clearX);
      if (t > 7300 && t < 9800) {                      // the hand wipes left to right
        float p = clamp01((t - 7300) / 2500.0f);
        int hx = -10 + (int)(p * 150), hy = 40 + (int)(3 * sinf(p * 18));
        drawMittenSz(hx, hy, 1, 16, 18);
      }
      break;
    }
    case SK_HOT: {
      float pulse = 3 + 2 * sinf(now / 300.0f);
      drawSun(108, 11 + dy, 7, now, pulse);
      for (int i = 0; i < 4; i++) {                    // heat shimmer rising from below
        int x = 12 + i * 30, y = 62 - (int)((now / 50 + i * 9) % 12);
        for (int k = 0; k < 6; k++) clipPx(x + k, y + (int)lroundf(sinf((k + now / 80.0f) * 1.3f)));
      }
      if (t > IN_MS && t < 6500) drawTear(100, 26 + (int)((t / 140) % 8));
      if (t > 6000 && t < 13000) {                     // fanning: the hand waves beside the face
        float p = (t - 6000) / 1000.0f;
        float in = smooth(p) * smooth((13000 - t) / 700.0f);
        int hx = 116 + (int)(24 * (1 - in)), hy = 40 + (int)(5 * sinf(p * 25));
        drawMittenSz(hx, hy, -1, 14, 16);
        if (in > 0.8f) {                               // little air lines toward the face
          int o = (int)((t / 90) % 4);
          clipLine(hx - 12 - o, hy - 3, hx - 16 - o, hy - 3);
          clipLine(hx - 12 - o, hy + 3, hx - 16 - o, hy + 3);
        }
      }
      break;
    }
    case SK_NIGHT: {
      drawStars(now, dy);
      drawMoon(110, 10 + dy);
      for (uint32_t s : { 7000u, 11500u }) {
        if (t >= s && t < s + 1300) {
          float p = clamp01((t - s) / 900.0f);
          int hx = 6 + (int)(p * 84), hy = 3 + (int)(p * 15) + dy;
          int tail = (t - s < 900) ? 12 : 12 - (int)((t - s - 900) / 35);
          if (tail > 0) clipLine(hx, hy, hx - tail, hy - tail * 15 / 84);
          if (t - s >= 900) { clipPx(hx + 2, hy - 2); clipPx(hx + 3, hy + 1); clipPx(hx - 1, hy + 3); }
          else { clipPx(hx + 1, hy); clipPx(hx, hy + 1); clipPx(hx, hy - 1); }
        }
      }
      break;
    }
    default: break;
  }
}

// ---------------- When ----------------
// returns true when it started the sky act
bool skyTick(uint32_t now) {
  if (running) return false;
  // the weather changed to rain or a storm, or the rain stopped: say something about it soon
  if (weather.valid && weather.fetchedAt != seenFetch) {
    seenFetch = weather.fetchedAt;
    uint8_t k = kindFromWeather();
    bool wet = (k == SK_RAIN || k == SK_STORM), wasWet = (seenKind == SK_RAIN || seenKind == SK_STORM);
    if (seenKind != 255 && k != seenKind && (wet || wasWet)) { pendingAt = now; Serial.println("sky: the weather changed"); }
    seenKind = k;
  }
  if (!cfg.sky || !cfg.acts) return false;
  if (pendingAt && now - pendingAt > 15UL * 60000UL) pendingAt = 0;        // too late, forget it
  if (!pendingAt && now < nextRoll) return false;
  if (!pendingAt) nextRoll = now + 60000;
  if (actRunning() || asleep || portalActive || scene != SC_FACE || mode != MODE_FACE) return false;
  if (attention == AT_NIGHT || attention == AT_CLOCK || inQuiet()) return false;
  if (now < reactionUntil || now - lastInteraction < 20000) return false;
  if (pendingAt) { pendingAt = 0; startKind(kindFromWeather(), now); return true; }
  if (lastEnd && now - lastEnd < 30UL * 60000UL) return false;
  if (random(10000) < (long)(cfg.sky_ph / 60.0f * userActFactor() * 10000)) { startKind(kindFromWeather(), now); return true; }
  return false;
}
