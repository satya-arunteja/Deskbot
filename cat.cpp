// cat.cpp - Chinnu, the bot's cat. Small (~22 px), drawn from simple shapes so it can move smoothly:
// pointed ears, round head, oval body, legs that walk, a long tail that sways.
//
// A visit (~25-40 s): Chinnu walks in along the bottom, the bot notices ("chinnu!"), then one of:
//   sit   : sits below the face and grooms (licks its paw), tail swishing
//   nap   : curls up and sleeps (little z), the bot gets calm and a bit sleepy too
//   play  : the bot's hand comes down, Chinnu bats at it and pounces; the bot giggles
//   jump  : Chinnu suddenly jumps up at the face; the bot gets a fright, then laughs
//   snub  : walks halfway, stops, looks at the bot... and walks off; the bot pouts
// then walks out the other side (the bot waves). A tap = you pet Chinnu: it purrs (hearts), stays longer.
// Your mood (phone, "You") changes which visits come and how often:
//   normal: any   busy: quiet ones (nap, sit, snub), half as often   tired: mostly naps
//   happy : play and jump, a bit more often   low: sits close and naps with the bot, 1.5x as often
// Its name shows only on the first visit of the day.
// When: cat_pd visits a day (08:00-22:00, at least 90 min apart, only when the bot is idle).
// Commands: cat | cat sit|nap|play|jump|snub | cat name <name>
#include "deskbot.h"
#include <Preferences.h>

// ---------------- Drawing Chinnu ----------------
enum CatPoseKind : uint8_t { CP_STAND, CP_SIT, CP_CURL, CP_JUMP };
struct CatPose {
  CatPoseKind kind = CP_STAND;
  float x = 64, ground = 63;     // body centre x, ground line
  int8_t dir = 1;                // 1 = facing right, -1 = left
  float legs = 0;                // walk cycle 0..1
  float tail = 0;                // sway -1..1
  float lift = 0;                // jump height in px
  bool eyesShut = false;
  uint8_t paw = 0;               // 0 none, 1 to the mouth (grooming), 2 forward (batting)
  float headDy = 0;              // head bob
};

static int cx_(const CatPose& p, float dx) { return (int)lroundf(p.x + dx * p.dir); }

static void thick(int x0, int y0, int x1, int y1) {   // 2 px wide line
  clipLine(x0, y0, x1, y1); clipLine(x0 + 1, y0, x1 + 1, y1);
}
static void ear(int x, int y, int dir) {              // small filled triangle, tip up (leans with dir)
  clipPx(x + dir, y - 3);
  clipSpan(x, x + 1, y - 2); if (dir < 0) clipSpan(x - 1, x, y - 2);
  clipSpan(x - 1, x + 1, y - 1);
  clipSpan(x - 1, x + 2, y);
}
static void head(const CatPose& p, int hx, int hy) {
  fillDisc(hx, hy, 4);
  ear(hx - 2, hy - 3, -p.dir > 0 ? 1 : -1);
  ear(hx + 2, hy - 3, p.dir);
  clipPx(hx + 4 * p.dir, hy + 1);                     // snout
  u8g2.setDrawColor(0);
  int ex = hx + 1 * p.dir;
  if (p.eyesShut) clipSpan(min(ex, ex + p.dir), max(ex, ex + p.dir), hy);
  else { clipPx(ex, hy - 1); clipPx(ex, hy); }
  u8g2.setDrawColor(1);
}
static void tailCurve(int x0, int y0, int x1, int y1, int x2, int y2) {   // quadratic curve, 2 px
  for (int i = 0; i <= 14; i++) {
    float t = i / 14.0f, a = (1 - t) * (1 - t), b = 2 * (1 - t) * t, c = t * t;
    int x = (int)lroundf(a * x0 + b * x1 + c * x2), y = (int)lroundf(a * y0 + b * y1 + c * y2);
    clipPx(x, y); clipPx(x + 1, y); clipPx(x, y + 1);
  }
}

void drawCat(const CatPose& p) {
  int g = (int)lroundf(p.ground - p.lift);
  float sw = p.tail * 3;
  switch (p.kind) {
    case CP_STAND:
    case CP_JUMP: {
      bool jump = p.kind == CP_JUMP;
      // tail first (behind the body): up from the rear
      tailCurve(cx_(p, -7), g - 8, cx_(p, -12), g - 10, cx_(p, -11 + sw), g - 17);
      fillRRect((int)lroundf(p.x) - 8, g - 10, 17, 6, 3);           // body
      // legs: front pair and back pair, swinging opposite
      float s = sinf(p.legs * TWO_PI) * 2.0f;
      if (jump) {
        thick(cx_(p, 5), g - 5, cx_(p, 9), g - 1);  thick(cx_(p, 3), g - 5, cx_(p, 7), g);
        thick(cx_(p, -5), g - 5, cx_(p, -9), g - 1); thick(cx_(p, -7), g - 5, cx_(p, -11), g);
      } else {
        thick(cx_(p, 5), g - 5, cx_(p, 5 + s), g - 1);
        thick(cx_(p, 2), g - 5, cx_(p, 2 - s), g - 1);
        thick(cx_(p, -4), g - 5, cx_(p, -4 - s), g - 1);
        thick(cx_(p, -7), g - 5, cx_(p, -7 + s), g - 1);
      }
      head(p, cx_(p, 10), g - 12 + (int)p.headDy);
      break;
    }
    case CP_SIT: {
      // tail curls along the ground to the front
      tailCurve(cx_(p, -5), g - 2, cx_(p, 0), g + 1, cx_(p, 7 + sw * 0.5f), g - 1);
      fillDisc(cx_(p, -2), g - 5, 5);                                 // haunch
      fillRRect(min(cx_(p, -2), cx_(p, 5)), g - 12, 8, 9, 3);         // chest
      thick(cx_(p, 3), g - 6, cx_(p, 3), g - 1);                      // front legs
      if (p.paw == 1) thick(cx_(p, 5), g - 8, cx_(p, 6), g - 14);     // paw up to the mouth
      else if (p.paw == 2) thick(cx_(p, 5), g - 8, cx_(p, 11), g - 10);   // paw out, batting
      else thick(cx_(p, 5), g - 6, cx_(p, 5), g - 1);
      head(p, cx_(p, 3), g - 15 + (int)p.headDy);
      break;
    }
    case CP_CURL: {
      // a round loaf, head resting at the front, tail wrapped round the bottom
      fillRRect((int)lroundf(p.x) - 9, g - 9, 19, 9, 4);
      tailCurve(cx_(p, -9), g - 3, cx_(p, -2), g + 1, cx_(p, 6), g - 1);
      u8g2.setDrawColor(0); clipSpan(min(cx_(p, -7), cx_(p, 5)), max(cx_(p, -7), cx_(p, 5)), g - 2); u8g2.setDrawColor(1);
      tailCurve(cx_(p, -9), g - 3, cx_(p, -2), g + 1, cx_(p, 6), g - 1);
      CatPose q = p; q.eyesShut = true;
      head(q, cx_(p, 8), g - 6 + (int)p.headDy);
      break;
    }
  }
}

// ---------------- Visits ----------------
enum CatVisit : uint8_t { CV_SIT, CV_NAP, CV_PLAY, CV_JUMP, CV_SNUB, CV_COUNT };
static const char* const VISIT_NAMES[CV_COUNT] = { "sit", "nap", "play", "jump", "snub" };
static const uint16_t MID_MS[CV_COUNT] = { 12000, 16000, 11000, 6000, 3500 };

static bool visiting = false;
static CatVisit visit = CV_SIT;
static int8_t fromDir = 1;                          // 1 = enters from the left, walking right
static uint32_t t0 = 0, petUntil = 0, extra = 0, lastVisit = 0, nextRoll = 0;
static char catNm[13] = "chinnu";
static int nameDay = -1;
static bool showName = false;
// how likely each visit is, by your mood            sit nap play jump snub
static const uint8_t VISIT_W[5][CV_COUNT] = { {  3,  2,  3,   1,   1 },     // normal
                                              {  2,  4,  0,   0,   3 },     // busy
                                              {  2,  6,  0,   0,   1 },     // tired
                                              {  2,  1,  4,   3,   1 },     // happy
                                              {  5,  3,  1,   0,   0 } };   // low
static int pickVisit() {
  const uint8_t* w = VISIT_W[min((int)userMood(), 4)];
  int total = 0; for (int i = 0; i < CV_COUNT; i++) total += w[i];
  int r = random(total);
  for (int i = 0; i < CV_COUNT; i++) if ((r -= w[i]) < 0) return i;
  return CV_SIT;
}
static float moodVisits() {
  switch (userMood()) { case UM_BUSY: return 0.5f; case UM_HAPPY: return 1.3f; case UM_LOW: return 1.5f; default: return 1.0f; }
}
static const float WALK = 24;                        // px per second
static const float SPOT = 64;                        // where it stops (below the face)
static uint32_t inMs() { return (uint32_t)((SPOT + 14) / WALK * 1000); }
static uint32_t outMs() { return (uint32_t)((64 + 16) / WALK * 1000); }
static uint32_t totalMs() { return inMs() + MID_MS[visit] + extra + outMs(); }

const char* catName() { return catNm; }
void catBegin() {
  Preferences p; p.begin("phone", true);
  String n = p.getString("cat", "chinnu"); p.end();
  strlcpy(catNm, n.c_str(), sizeof(catNm));
}
void setCatName(const char* n) {
  while (*n == ' ') n++;
  if (!*n) return;
  strlcpy(catNm, n, sizeof(catNm));
  Preferences p; p.begin("phone", false); p.putString("cat", catNm); p.end();
  Serial.printf("cat: name is now %s\n", catNm);
}

bool catRunning() { return visiting; }
const char* catVisitName() { return VISIT_NAMES[visit]; }
int catProgress() { return visiting ? (int)min(100UL, (unsigned long)(millis() - t0) * 100UL / totalMs()) : 0; }

static void startVisit(int v, uint32_t now) {
  actStop();
  if (scene != SC_FACE) goScene(SC_FACE);
  mode = MODE_FACE;
  visit = (CatVisit)(v >= 0 ? v : pickVisit());
  struct tm ti;
  int day = nowTm(ti) ? ti.tm_yday : -2;
  showName = day != nameDay;                         // name only on the first visit of the day
  nameDay = day;
  fromDir = random(2) ? 1 : -1;
  t0 = now; extra = 0; petUntil = 0; visiting = true;
  Serial.printf("act: %s visits (%s)\n", catNm, VISIT_NAMES[visit]);
}
void catStart(const char* what, uint32_t now) {
  if (what && *what) {
    for (int i = 0; i < CV_COUNT; i++) if (!strcmp(what, VISIT_NAMES[i])) { startVisit(i, now); return; }
    Serial.println("cat visits: sit nap play jump snub");
    return;
  }
  startVisit(-1, now);
}
void catStop() {
  if (!visiting) return;
  visiting = false; lastVisit = millis();
  faceOffX = faceOffY = 0; faceScale = 1;
}
void catInterrupt(uint32_t now) {                    // you pet Chinnu
  if (!visiting) return;
  uint32_t t = now - t0;
  if (t > inMs() && t < inMs() + MID_MS[visit] + extra) { petUntil = now + 2500; if (extra < 15000) extra += 3000; }
}

// where Chinnu is and how it stands, at time t
static CatPose poseAt(uint32_t now, uint32_t t, float& phaseOut) {
  CatPose p;
  uint32_t mid0 = inMs(), mid1 = mid0 + MID_MS[visit] + extra;
  p.dir = fromDir;
  p.tail = sinf(now / 600.0f);
  float edge = fromDir > 0 ? -14 : 142;
  phaseOut = 0;
  if (t < mid0 && visit != CV_SNUB) {               // walking in
    float d = t / 1000.0f * WALK;
    p.x = edge + fromDir * d;
    p.legs = fmodf(d / 14.0f, 1.0f);
    return p;
  }
  if (visit == CV_SNUB) {                            // walks in, stops halfway, looks, walks on
    float stopAt = SPOT - fromDir * 18;
    float walkIn = fabsf(stopAt - edge) / WALK * 1000;
    if (t < walkIn) { float d = t / 1000.0f * WALK; p.x = edge + fromDir * d; p.legs = fmodf(d / 14.0f, 1.0f); return p; }
    uint32_t s = t - (uint32_t)walkIn;
    if (s < 2200) { p.x = stopAt; p.dir = (s > 500 && s < 1700) ? -fromDir : fromDir; p.tail = 0.8f * sinf(now / 250.0f); phaseOut = 1; return p; }
    float d = (s - 2200) / 1000.0f * WALK * 1.4f;
    p.x = stopAt + fromDir * d; p.legs = fmodf(d / 14.0f, 1.0f); phaseOut = 2;
    return p;
  }
  if (t >= mid1) {                                   // walking out the other side
    float d = (t - mid1) / 1000.0f * WALK;
    p.x = SPOT + fromDir * d; p.legs = fmodf(d / 14.0f, 1.0f);
    phaseOut = 3;
    return p;
  }
  uint32_t m = t - mid0;                             // the middle part
  p.x = SPOT;
  phaseOut = 1;
  switch (visit) {
    case CV_SIT:
      p.kind = CP_SIT;
      if (m > 2500 && m < 9500) {                    // grooming: paw to mouth, head bobbing
        p.paw = 1; p.headDy = (m / 220) % 2; p.eyesShut = true;
        p.dir = fromDir;
      } else if (m >= 9500) { p.dir = -fromDir; }     // looks at the bot... (turns)
      p.tail = 0.6f * sinf(now / 450.0f);
      break;
    case CV_NAP:
      p.kind = m < 1500 ? CP_SIT : CP_CURL;
      p.tail = 0;
      p.headDy = (m > 1500 && (now / 1400) % 2) ? 1 : 0;   // breathing
      break;
    case CV_PLAY: {
      p.kind = CP_SIT; p.dir = fromDir;
      uint32_t c = m % 2600;
      if (m > 1500 && c < 900) p.paw = 2;
      if (m > 6000 && m < 7200) {                    // pounce
        float q = (m - 6000) / 1200.0f;
        p.kind = CP_JUMP; p.lift = 14 * sinf(q * PI); p.x = SPOT + fromDir * 8 * q;
      }
      if (m >= 7200) p.x = SPOT + fromDir * 8;
      p.tail = sinf(now / 180.0f);                   // excited tail
      break;
    }
    case CV_JUMP: {
      p.kind = CP_SIT; p.dir = fromDir;
      if (m > 1500 && m < 2600) {                    // leaps up at the face
        float q = (m - 1500) / 1100.0f;
        p.kind = CP_JUMP; p.lift = 30 * sinf(q * PI);
      }
      break;
    }
    default: break;
  }
  return p;
}

bool catFace(uint32_t now, ExprId& want, uint16_t& fx) {
  if (!visiting) return false;
  uint32_t t = now - t0;
  if (t >= totalMs() || (visit == CV_SNUB && t > inMs() + 5000 + outMs())) { catStop(); Serial.println("act: cat left"); return false; }
  float ph; CatPose p = poseAt(now, t, ph);
  fx = 0;
  faceScale = 0.9f; faceOffY = -6; faceOffX = 0;
  glanceTX = constrain((p.x - 64) / 4.5f, -12.0f, 12.0f);
  glanceTY = 6;                                      // looking down at Chinnu
  uint32_t m = t > inMs() ? t - inMs() : 0;
  want = E_CURIOUS;
  if (t < 1200) want = E_CURIOUS;
  else if (t < inMs()) want = E_HAPPY;
  else if (ph >= 3) want = (t - (inMs() + MID_MS[visit] + extra) < 1500) ? E_HAPPY : E_LONELY;
  else switch (visit) {
    case CV_SIT:  want = m > 9500 ? E_LOVE : E_HAPPY; break;
    case CV_NAP:  want = m < 4000 ? E_LOVE : E_CALM; if (m > 9000) want = E_DROWSY; break;
    case CV_PLAY: want = (m > 6000 && m < 7400) ? E_SURPRISED : (m > 7400 ? E_GIGGLE : E_JOY); break;
    case CV_JUMP:
      if (m > 1500 && m < 2700) { want = E_SCARED; glanceTY = -4; faceOffY = -9; }
      else if (m >= 2700) want = E_GIGGLE;
      break;
    case CV_SNUB: want = ph == 1 ? E_HAPPY : (ph == 2 ? E_POUT : E_HAPPY); break;
    default: break;
  }
  if (now < petUntil) want = E_LOVE;
  return true;
}

static void drawZ(int x, int y, uint32_t now) {
  int o = (int)((now / 400) % 6);
  u8g2.setFont(u8g2_font_4x6_tf);
  u8g2.drawStr(x + o / 2, y - o, "z");
}
static void drawHeart(int x, int y) {
  clipPx(x - 2, y - 1); clipPx(x - 1, y - 2); clipPx(x + 1, y - 2); clipPx(x + 2, y - 1);
  clipSpan(x - 2, x + 2, y - 1); clipSpan(x - 2, x + 2, y); clipSpan(x - 1, x + 1, y + 1); clipPx(x, y + 2);
}

void catDraw(uint32_t now) {
  if (!visiting) return;
  uint32_t t = now - t0;
  float ph; CatPose p = poseAt(now, t, ph);
  uint32_t m = t > inMs() ? t - inMs() : 0;
  // the bot's hand comes down to play
  if (visit == CV_PLAY && ph == 1) {
    int hx = (int)SPOT + fromDir * 15;
    int hy = 44 + (int)(3 * sinf(now / 160.0f));
    if (m > 6000) hy = 40;
    drawMittenSz(hx, hy, -fromDir, 12, 13);
  }
  // a dark gap round Chinnu so it reads over anything behind it
  u8g2.setDrawColor(0); fillRRect((int)p.x - 14, (int)(p.ground - p.lift) - 19, 28, 20, 4); u8g2.setDrawColor(1);
  drawCat(p);
  // name bubble when it first arrives
  if (showName && t > 900 && t < 3200) {
    u8g2.setFont(u8g2_font_4x6_tf);
    int w = u8g2.getStrWidth(catNm);
    int bx = constrain((int)p.x - w / 2, 1, 127 - w);
    u8g2.drawStr(bx, 44, catNm);
  }
  if (visit == CV_NAP && ph == 1 && m > 3000) drawZ((int)p.x + 10 * p.dir, 48, now);
  if (now < petUntil) {                              // purring
    int k = (int)((petUntil - now) / 300) % 3;
    drawHeart((int)p.x + 4, 44 - k * 2);
    if (k != 1) drawHeart((int)p.x - 6, 46 - k);
  }
  if (visit == CV_JUMP && m > 1500 && m < 2700) {   // fright lines
    clipLine(30, 10, 26, 6); clipLine(98, 10, 102, 6); clipLine(64, 4, 64, 0);
  }
}

// ---------------- When ----------------
bool catTick(uint32_t now) {
  if (visiting || !cfg.cat || !cfg.acts) return false;
  if (now < nextRoll) return false;
  nextRoll = now + 60000;
  if (actRunning() || asleep || portalActive || scene != SC_FACE || mode != MODE_FACE) return false;
  if (attention == AT_NIGHT || inQuiet() || now < reactionUntil || now - lastInteraction < 20000) return false;
  struct tm ti;
  if (nowTm(ti) && (ti.tm_hour < 8 || ti.tm_hour >= 22)) return false;
  if (lastVisit && now - lastVisit < 90UL * 60000UL) return false;
  // cat_pd visits over the 14 waking hours: chance per minute
  if (random(100000) < (long)(cfg.cat_pd * moodVisits() / (14.0f * 60) * 100000)) { startVisit(-1, now); return true; }
  return false;
}
