// deskbot - Step 1b: wake-up intro, Wi-Fi scenes, paw "Hi!" wave,
//                    anime effects per mood, squash-and-stretch
#include <U8g2lib.h>
#include <SPI.h>
#include <WiFi.h>
#include <WiFiMulti.h>
#include <ArduinoOTA.h>
#include "secrets.h"

// ---------------- Hardware ----------------
#define PIN_CLK 18
#define PIN_DIN 23
#define PIN_CS   5
#define PIN_DC  19
#define PIN_RST 21
#define PIN_BTN  0   // BOOT button on the board

U8G2_SSD1309_128X64_NONAME0_F_4W_HW_SPI u8g2(U8G2_R0, PIN_CS, PIN_DC, PIN_RST);

// ---------------- Types ----------------
enum Mood : uint8_t { NEUTRAL, HAPPY, SAD, SLEEPY, ANGRY, BORED, MOOD_COUNT };
const char* MOOD_NAMES[MOOD_COUNT] = { "neutral", "happy", "sad", "sleepy", "angry", "bored" };

enum Scene : uint8_t { SC_WAKE, SC_WIFI_SEARCH, SC_WIFI_OK, SC_WIFI_FAIL, SC_HI, SC_FACE };
const char* SCENE_NAMES[] = { "wake", "wifi-search", "wifi-ok", "wifi-fail", "hi", "face" };

enum : uint8_t { EV_TAP, EV_DTAP, EV_LONG };

struct EyeShape {
  float w, h, r;     // eye size and corner radius
  float dx, dy;      // offset: where the eyes sit / look
  float lidTop;      // flat top lid
  float lidAngry;    // slanted lid, deeper at the inner corner
  float lidSad;      // slanted lid, deeper at the outer corner
  float happyCut;    // curved cut from below (smiling eyes)
};

const EyeShape MOOD_SHAPES[MOOD_COUNT] = {
  //  w   h   r  dx  dy  top angry sad happy
  { 26, 28,  7,  0,  0,  0,  0,  0,  0 },   // neutral (resting face)
  { 28, 26,  8,  0, -2,  0,  0,  0, 11 },   // happy
  { 24, 22,  6,  0,  5,  0,  0, 10,  0 },   // sad
  { 28, 10,  3,  0,  8,  0,  0,  0,  0 },   // sleepy
  { 26, 24,  4,  0,  0,  0, 12,  0,  0 },   // angry
  { 28, 26,  5,  0,  2, 12,  0,  0,  0 },   // bored
};

// ---------------- Timing (ms) ----------------
const uint32_t FRAME_MS        = 33;     // ~30 fps
const uint32_t BLINK_MS        = 160;
const uint32_t WAKE_MS         = 1300;
const uint32_t WIFI_TIMEOUT_MS = 10000;
const uint32_t WIFI_OK_MS      = 1800;
const uint32_t WIFI_FAIL_MS    = 1400;
const uint32_t HI_MS           = 3000;
const uint32_t TOAST_MS        = 1800;

const float EYE_LX = 40, EYE_RX = 88, EYE_Y = 32;

// ---------------- State ----------------
uint32_t lastFrame = 0, fpsFrames = 0, fpsLast = 0, fpsValue = 0;

Mood mood = NEUTRAL;
Mood reactionMood = HAPPY;
uint32_t reactionUntil = 0;
Mood fxMood = NEUTRAL;            // mood whose anime effects are drawn

Scene scene = SC_WAKE;
uint32_t sceneStart = 0;
bool fullIntro = true;            // power-on: wake -> wifi -> hi; from sleep: wake -> face
bool sceneGlance = false;         // true = the scene decides where the eyes look

EyeShape cur = MOOD_SHAPES[NEUTRAL];
float openK = 0.06f;              // eye openness during wake-up
float pop = 0, popVel = 0;        // squash-and-stretch spring
uint8_t lastKey = 255;
int shakeX = 0;

float glanceX = 0, glanceY = 0, glanceTX = 0, glanceTY = 0;
uint32_t nextGlance = 0, nextBlink = 0, blinkStart = 0;
bool blinking = false, asleep = false;

uint32_t toastUntil = 0;
bool toastOk = true;

WiFiMulti wifiMulti;
volatile bool wifiUp = false;
bool otaReady = false, wifiWasUp = false;

// ---------------- Math helpers ----------------
float clamp01(float x) { return x < 0 ? 0 : (x > 1 ? 1 : x); }
float lerpf(float a, float b, float t) { return a + (b - a) * t; }
float approach(float c, float t, float k) { return c + (t - c) * k; }
float easeOut(float t) { t = clamp01(t); return 1 - (1 - t) * (1 - t) * (1 - t); }
float easeOutBack(float t) {           // overshoots a little, then settles
  t = clamp01(t);
  const float c1 = 1.70158f, c3 = c1 + 1;
  return 1 + c3 * powf(t - 1, 3) + c1 * powf(t - 1, 2);
}

// ---------------- Drawing primitives ----------------
// Arc around (cx,cy). Angles in degrees: 0 = up, clockwise.
void drawArc(float cx, float cy, float r, float a0, float a1) {
  if (r < 1) return;
  float step = 57.3f / r;              // ~1 pixel per step
  for (float a = a0; a <= a1; a += step) {
    float rad = a * DEG_TO_RAD;
    int x = (int)roundf(cx + r * sinf(rad));
    int y = (int)roundf(cy - r * cosf(rad));
    if (x >= 0 && x < 128 && y >= 0 && y < 64) u8g2.drawPixel(x, y);
  }
}

void drawSparkle(int x, int y, int s) {
  if (x - s < 0 || x + s > 127 || y - s < 0 || y + s > 63) return;
  u8g2.drawLine(x - s, y, x + s, y);
  u8g2.drawLine(x, y - s, x, y + s);
}

void drawBlush(int cx, int cy) {        // three short diagonal lines
  if (cx - 7 < 0 || cx + 8 > 127 || cy - 2 < 0 || cy + 3 > 63) return;
  for (int i = -1; i <= 1; i++) {
    int x = cx + i * 5;
    u8g2.drawLine(x - 1, cy + 2, x + 2, cy - 1);
  }
}

void drawTear(int x, int y) {           // also used as a sweat drop
  if (x < 3 || x > 124 || y < 5 || y > 66) return;
  u8g2.drawDisc(x, y, 2);
  u8g2.drawTriangle(x - 2, y, x + 2, y, x, y - 5);
}

void drawZ(int x, int y, int s) {
  if (x < 0 || x + s > 127 || y < 0 || y + s > 63) return;
  u8g2.drawLine(x, y, x + s, y);
  u8g2.drawLine(x + s, y, x, y + s);
  u8g2.drawLine(x, y + s, x + s, y + s);
}

void drawVein(float cx, float cy, float k) {   // manga anger mark
  float d = 4 * k, r = 3.5f * k;
  const int8_t sx[4] = { 1, -1, -1, 1 }, sy[4] = { -1, -1, 1, 1 };
  const float facing[4] = { 225, 135, 45, 315 };  // each piece curves toward the centre
  for (int i = 0; i < 4; i++) {
    float px = cx + sx[i] * d, py = cy + sy[i] * d;
    drawArc(px, py, r, facing[i] - 50, facing[i] + 50);
    drawArc(px, py, r - 1, facing[i] - 50, facing[i] + 50);
  }
}

void drawCheck(int x, int y) {
  if (x < 0 || x + 10 > 127 || y < 5 || y + 5 > 63) return;
  for (int o = 0; o < 2; o++) {
    u8g2.drawLine(x, y + o, x + 3, y + 3 + o);
    u8g2.drawLine(x + 3, y + 3 + o, x + 9, y - 4 + o);
  }
}

void drawWifiIcon(float cx, float cy, int level, float k) {
  if (cy >= 3) u8g2.drawDisc((int)cx, (int)cy, max(1, (int)(2 * k)));
  for (int i = 1; i <= level && i <= 3; i++) {
    float r = (4.0f * i + 1) * k;
    drawArc(cx, cy, r, -45, 45);
    drawArc(cx, cy, r - 1, -45, 45);
  }
}

void rotPt(float lx, float ly, float px, float py, float c, float s, int& x, int& y) {
  x = (int)(px + lx * c - ly * s);
  y = (int)(py + lx * s + ly * c);
}

// Cat paw on a forearm; (px,py) = elbow pivot below the screen
void drawPaw(float px, float py, float ang) {
  float c = cosf(ang), s = sinf(ang);
  int ax, ay, bx, by, cx2, cy2, dx2, dy2, x, y;
  rotPt(-7,   0, px, py, c, s, ax, ay);
  rotPt( 7,   0, px, py, c, s, bx, by);
  rotPt( 7, -34, px, py, c, s, cx2, cy2);
  rotPt(-7, -34, px, py, c, s, dx2, dy2);
  u8g2.drawTriangle(ax, ay, bx, by, cx2, cy2);        // forearm
  u8g2.drawTriangle(ax, ay, cx2, cy2, dx2, dy2);
  rotPt(0, -38, px, py, c, s, x, y);
  u8g2.drawDisc(x, y, 11);                             // palm
  const int8_t tx[4] = { -9, -3, 3, 9 }, ty[4] = { -50, -54, -54, -50 };
  for (int i = 0; i < 4; i++) {                        // toes
    int a, b;
    rotPt(tx[i], ty[i], px, py, c, s, a, b);
    u8g2.drawDisc(a, b, 3);
  }
  u8g2.setDrawColor(0);
  rotPt(0, -36, px, py, c, s, x, y);
  u8g2.drawFilledEllipse(x, y, 5, 4);                  // paw pad
  u8g2.setDrawColor(1);
}

void drawHiBubble(int x, int y) {
  const int w = 30, h = 16;
  u8g2.setFont(u8g2_font_helvB10_tf);
  u8g2.drawRFrame(x, y, w, h, 4);
  u8g2.drawStr(x + 5, y + 13, "Hi!");
  u8g2.drawLine(x + w - 1, y + h - 5, x + w + 6, y + h - 1);   // tail toward the paw
  u8g2.drawLine(x + w + 6, y + h - 1, x + w - 4, y + h - 1);
}

void drawMessage(const char* msg, int pct) {
  u8g2.setPowerSave(0);
  u8g2.setContrast(255);
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(10, 24, msg);
  u8g2.drawFrame(10, 36, 108, 10);
  u8g2.drawBox(12, 38, (104 * pct) / 100, 6);
  u8g2.sendBuffer();
}

// ---------------- Eyes ----------------
float blinkScale(uint32_t now) {
  if (!blinking) return 1.0f;
  float p = clamp01((now - blinkStart) / (float)BLINK_MS);
  return 1.0f - 0.9f * sinf(PI * p);
}

void drawEye(float cx, float cy, const EyeShape& s, float scale, bool leftEye) {
  int w = (int)(s.w * (1.0f + 0.30f * pop));                     // squash...
  int h = max(2, (int)(s.h * (1.0f - 0.20f * pop) * scale));     // ...and stretch
  int x = (int)(cx - w / 2.0f + s.dx + glanceX) + shakeX;
  int y = (int)(cy - h / 2.0f + s.dy + glanceY);
  int r = (int)s.r;
  r = min(r, w / 2 - 1);
  r = min(r, h / 2 - 1);

  u8g2.setDrawColor(1);
  if (r >= 1) u8g2.drawRBox(x, y, w, h, r);
  else        u8g2.drawBox(x, y, w, h);

  u8g2.setDrawColor(0);                                          // cut lids out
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

// ---------------- Anime effects per mood ----------------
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
      int off = (now / 120) % 4;                               // gloom lines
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
      float k = 1.0f + 0.3f * fmaxf(0, sinf(now * 0.012f));  // throbbing
      drawVein(rx + hw + 6, ey - hh - 2, k);
      break;
    }
    case BORED: {
      int n = (now / 450) % 4;                                 // "..." one dot at a time
      for (int i = 0; i < n; i++) {
        int x = (int)(rx + hw + 4 + i * 5), y = (int)(ey - hh - 4);
        if (x + 2 <= 127 && y >= 0) u8g2.drawBox(x, y, 2, 2);
      }
      uint32_t c = now % 4000;                                 // sigh puff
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

// ---------------- Scenes ----------------
void goScene(Scene s) {
  scene = s;
  sceneStart = millis();
  if (s != SC_WAKE) { openK = 1.0f; u8g2.setContrast(255); }
  Serial.printf("scene: %s\n", SCENE_NAMES[s]);
}

float wakeOpen(uint32_t t) {   // half open -> blink -> full open with a bounce
  if (t < 300)  return 0.06f;
  if (t < 650)  return lerpf(0.06f, 0.5f, easeOut((t - 300) / 350.0f));
  if (t < 800)  return lerpf(0.5f, 0.06f, (t - 650) / 150.0f);
  if (t < 1100) return lerpf(0.06f, 1.0f, easeOutBack((t - 800) / 300.0f));
  return 1.0f;
}

// Decides the target eye shape for this frame and moves between scenes
EyeShape sceneTarget(uint32_t now) {
  uint32_t t = now - sceneStart;
  EyeShape e = MOOD_SHAPES[NEUTRAL];
  sceneGlance = true;
  fxMood = NEUTRAL;

  switch (scene) {
    case SC_WAKE:
      openK = wakeOpen(t);
      glanceTX = 0; glanceTY = 0;
      u8g2.setContrast(t < 420 ? (uint8_t)(t * 255 / 420) : 255);   // fade in
      if (t >= WAKE_MS) {
        if (!fullIntro) goScene(SC_FACE);
        else goScene(wifiUp ? SC_WIFI_OK : SC_WIFI_SEARCH);
      }
      break;

    case SC_WIFI_SEARCH:
      e.w = 22; e.h = 20; e.r = 6; e.dy = 12;
      glanceTX = sinf(now * 0.003f) * 10; glanceTY = -2;
      if (wifiUp) goScene(SC_WIFI_OK);
      else if (t > WIFI_TIMEOUT_MS) goScene(SC_WIFI_FAIL);
      break;

    case SC_WIFI_OK:
      if (t < WIFI_OK_MS - 450) {
        e = MOOD_SHAPES[HAPPY]; e.w = 24; e.h = 22; e.dy = 12; e.happyCut = 9;
      }
      glanceTX = 0; glanceTY = -2;
      if (t > WIFI_OK_MS) goScene(SC_HI);
      break;

    case SC_WIFI_FAIL:
      e = MOOD_SHAPES[SAD]; e.dy = 12; e.h = 18;
      glanceTX = 0; glanceTY = -2;
      if (t > WIFI_FAIL_MS) goScene(SC_HI);
      break;

    case SC_HI:
      e = MOOD_SHAPES[HAPPY];
      e.dx = (t > HI_MS - 400) ? 0 : -18;      // make room for the paw
      glanceTX = 0; glanceTY = 0;
      if (t > HI_MS) goScene(SC_FACE);
      break;

    case SC_FACE:
    default:
      sceneGlance = false;
      fxMood = (now < reactionUntil) ? reactionMood : mood;
      e = MOOD_SHAPES[fxMood];
      break;
  }
  return e;
}

void updateFace(uint32_t now) {
  EyeShape t = sceneTarget(now);

  // squash-and-stretch spring: kicked on every mood or scene change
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
    nextGlance = now + random(1500, 5000);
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

void render(uint32_t now) {
  uint32_t t = now - sceneStart;
  float s = blinkScale(now) * openK;

  u8g2.clearBuffer();
  drawEye(EYE_LX, EYE_Y, cur, s, true);
  drawEye(EYE_RX, EYE_Y, cur, s, false);

  float lx = EYE_LX + cur.dx + glanceX, rx = EYE_RX + cur.dx + glanceX;
  float ey = EYE_Y + cur.dy + glanceY, hw = cur.w / 2, hh = cur.h / 2;

  switch (scene) {
    case SC_WIFI_SEARCH:
      drawWifiIcon(64, 18, (now / 280) % 4, 1.0f);     // arcs fill one by one
      break;

    case SC_WIFI_OK: {
      float k = (t < 350) ? lerpf(0.6f, 1.0f, easeOutBack(t / 350.0f)) : 1.0f;
      float cy = 18;
      uint32_t leave = WIFI_OK_MS - 450;
      if (t > leave) { float p = clamp01((t - leave) / 450.0f); cy = 18 - p * p * 30; }  // float away
      drawWifiIcon(64, cy, 3, k);
      if (t < leave) {
        drawCheck(80, (int)cy - 2);
        drawSparkle(46, 8, 1 + (int)(3 * fabsf(sinf(now * 0.008f))));
        drawSparkle(95, 6, 1 + (int)(3 * fabsf(sinf(now * 0.008f + 1.5f))));
        drawBlush((int)lx, (int)(ey + hh + 5));
        drawBlush((int)rx, (int)(ey + hh + 5));
      }
      break;
    }

    case SC_WIFI_FAIL:
      drawWifiIcon(64, 18, 0, 1.0f);
      u8g2.drawLine(70, 8, 76, 14);                       // ✕
      u8g2.drawLine(76, 8, 70, 14);
      drawTear((int)(rx + hw + 4), (int)(ey - hh + 6));   // sweat drop
      break;

    case SC_HI: {
      float slide;
      if (t < 450) slide = easeOutBack(t / 450.0f);                                   // pop up
      else if (t > HI_MS - 400) { float p = clamp01((t - (HI_MS - 400)) / 400.0f); slide = 1 - p * p; }  // drop away
      else slide = 1.0f;
      float py = 78 + (1 - slide) * 60;

      bool waving = (t > 450 && t < HI_MS - 400);
      float phase = (t > 450) ? (t - 450) * 0.001f * 2.2f * TWO_PI : 0;   // 2.2 waves per second
      float ang = waving ? 0.35f * sinf(phase) : 0;
      drawPaw(110, py, ang);

      if (waving && fabsf(cosf(phase)) > 0.6f) {          // swish lines at mid-swing
        drawArc(110, py, 62, -24, -10);
        drawArc(110, py, 68, -20, -12);
        drawArc(110, py, 62, 10, 24);
        drawArc(110, py, 68, 12, 20);
      }
      if (t > 550 && t < HI_MS - 350) drawHiBubble(33, 0);
      drawBlush((int)lx, (int)(ey + hh + 5));
      drawBlush((int)rx, (int)(ey + hh + 5));
      break;
    }

    case SC_FACE:
      drawMoodFx(fxMood, now, lx, rx, ey, hw, hh);
      if (now < toastUntil) {                              // small Wi-Fi status pop-up
        drawWifiIcon(116, 12, toastOk ? 3 : 0, 0.6f);
        if (!toastOk) { u8g2.drawLine(120, 2, 124, 6); u8g2.drawLine(124, 2, 120, 6); }
      }
      break;

    default: break;
  }
  u8g2.sendBuffer();
}

// ---------------- Sleep ----------------
void goToSleep() {
  asleep = true;
  u8g2.setPowerSave(1);
  Serial.println("sleep: screen off (any input wakes)");
}

void wakeUp() {
  asleep = false;
  u8g2.setContrast(0);
  u8g2.setPowerSave(0);
  fullIntro = false;            // from sleep: short wake-up only
  openK = 0.06f;
  goScene(SC_WAKE);
  Serial.println("sleep: waking up");
}

// ---------------- Events (button, Serial, later touch/IMU) ----------------
void handleEvent(uint8_t e) {
  if (asleep) { wakeUp(); return; }
  if (scene != SC_FACE) { goScene(SC_FACE); Serial.println("event: intro skipped"); return; }
  switch (e) {
    case EV_TAP:
      reactionMood = HAPPY;
      reactionUntil = millis() + 1500;
      Serial.println("event: tap -> happy reaction");
      break;
    case EV_DTAP:
      mood = (Mood)((mood + 1) % MOOD_COUNT);
      Serial.printf("event: double-tap -> mood %s\n", MOOD_NAMES[mood]);
      break;
    case EV_LONG:
      Serial.println("event: long-press -> sleep");
      goToSleep();
      break;
  }
}

void pollButton() {
  static bool lastRaw = HIGH, stable = HIGH, longFired = false;
  static uint32_t lastChange = 0, pressStart = 0, lastRelease = 0;
  static uint8_t clicks = 0;
  uint32_t now = millis();
  bool raw = digitalRead(PIN_BTN);

  if (raw != lastRaw) { lastRaw = raw; lastChange = now; }
  if (now - lastChange > 25 && raw != stable) {
    stable = raw;
    if (stable == LOW) { pressStart = now; longFired = false; }
    else if (!longFired) { clicks++; lastRelease = now; }
  }
  if (stable == LOW && !longFired && now - pressStart > 600) {
    longFired = true; clicks = 0;
    handleEvent(EV_LONG);
  }
  if (clicks > 0 && stable == HIGH && now - lastRelease > 300) {
    handleEvent(clicks >= 2 ? EV_DTAP : EV_TAP);
    clicks = 0;
  }
}

// ---------------- Serial commands ----------------
void printHelp() {
  Serial.println("commands:");
  Serial.println("  mood neutral|happy|sad|sleepy|angry|bored");
  Serial.println("  tap | dtap | long     (fake button gestures)");
  Serial.println("  replay                (full intro: wake, wifi, hi)");
  Serial.println("  hi                    (paw wave only)");
  Serial.println("  sleep | wake | fps | wifi | help");
}

void handleCommand(char* cmd) {
  if (!strcmp(cmd, "help")) { printHelp(); }
  else if (!strncmp(cmd, "mood ", 5)) {
    for (uint8_t i = 0; i < MOOD_COUNT; i++) {
      if (!strcmp(cmd + 5, MOOD_NAMES[i])) {
        if (asleep) { asleep = false; u8g2.setPowerSave(0); }
        if (scene != SC_FACE) goScene(SC_FACE);
        mood = (Mood)i; reactionUntil = 0;
        Serial.printf("mood: %s\n", MOOD_NAMES[i]);
        return;
      }
    }
    Serial.println("unknown mood - type 'help'");
  }
  else if (!strcmp(cmd, "tap"))    handleEvent(EV_TAP);
  else if (!strcmp(cmd, "dtap"))   handleEvent(EV_DTAP);
  else if (!strcmp(cmd, "long"))   handleEvent(EV_LONG);
  else if (!strcmp(cmd, "sleep"))  goToSleep();
  else if (!strcmp(cmd, "wake"))   wakeUp();
  else if (!strcmp(cmd, "replay")) {
    asleep = false; u8g2.setPowerSave(0); u8g2.setContrast(0);
    fullIntro = true; openK = 0.06f; goScene(SC_WAKE);
  }
  else if (!strcmp(cmd, "hi"))     { if (asleep) { asleep = false; u8g2.setPowerSave(0); } goScene(SC_HI); }
  else if (!strcmp(cmd, "fps"))    Serial.printf("fps: %lu\n", (unsigned long)fpsValue);
  else if (!strcmp(cmd, "wifi")) {
    if (WiFi.status() == WL_CONNECTED)
      Serial.printf("wifi: %s, IP %s, signal %d dBm\n", WiFi.SSID().c_str(),
                    WiFi.localIP().toString().c_str(), WiFi.RSSI());
    else Serial.println("wifi: not connected (retrying in background)");
  }
  else Serial.println("unknown command - type 'help'");
}

void readSerial() {
  static char buf[64];
  static uint8_t len = 0;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (len) { buf[len] = 0; handleCommand(buf); len = 0; }
    } else if (len < sizeof(buf) - 1) {
      buf[len++] = c;
    }
  }
}

// ---------------- Wi-Fi + OTA ----------------
void wifiTask(void*) {                       // core 0: never freezes the face
  WiFi.setHostname(HOSTNAME);
  WiFi.mode(WIFI_STA);
  wifiMulti.addAP(WIFI1_SSID, WIFI1_PASS);
  if (strlen(WIFI2_SSID) > 0) wifiMulti.addAP(WIFI2_SSID, WIFI2_PASS);
  for (;;) {
    if (WiFi.status() != WL_CONNECTED) wifiMulti.run(8000);
    wifiUp = (WiFi.status() == WL_CONNECTED);
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}

void setupOTA() {
  ArduinoOTA.setHostname(HOSTNAME);
  ArduinoOTA.setPassword(OTA_PASSWORD);
  ArduinoOTA.onStart([]() { Serial.println("ota: start"); drawMessage("Updating...", 0); });
  ArduinoOTA.onProgress([](unsigned int p, unsigned int t) { drawMessage("Updating...", p * 100 / t); });
  ArduinoOTA.onEnd([]() {
    Serial.println("ota: done, restarting");
    drawMessage("Done! Restarting", 100);
    for (int c = 255; c >= 0; c -= 15) { u8g2.setContrast(c); delay(20); }   // fade out
  });
  ArduinoOTA.onError([](ota_error_t e) { Serial.printf("ota: error %u\n", e); });
  ArduinoOTA.begin();
  Serial.printf("ota: ready as %s.local\n", HOSTNAME);
}

void handleNetwork() {
  if (wifiUp != wifiWasUp) {
    if (wifiUp) Serial.printf("wifi: connected to %s, IP %s\n", WiFi.SSID().c_str(),
                              WiFi.localIP().toString().c_str());
    else        Serial.println("wifi: lost connection, retrying");
    if (scene == SC_FACE) { toastOk = wifiUp; toastUntil = millis() + TOAST_MS; }
    wifiWasUp = wifiUp;
  }
  if (wifiUp && !otaReady) { setupOTA(); otaReady = true; }
  if (otaReady) ArduinoOTA.handle();
}

// ---------------- Main ----------------
void setup() {
  Serial.begin(115200);
  pinMode(PIN_BTN, INPUT_PULLUP);
  randomSeed(esp_random());

  SPI.begin(PIN_CLK, -1, PIN_DIN, -1);   // no MISO, so GPIO 19 stays free for DC
  u8g2.begin();
  u8g2.setContrast(0);                   // start dark, the wake-up fades in

  xTaskCreatePinnedToCore(wifiTask, "wifi", 4096, nullptr, 1, nullptr, 0);

  nextBlink = WAKE_MS + 800;
  goScene(SC_WAKE);
  Serial.println("deskbot step 1b ready. Type 'help'.");
}

void loop() {
  uint32_t now = millis();

  pollButton();
  readSerial();
  handleNetwork();

  if (now - lastFrame >= FRAME_MS) {
    lastFrame = (now - lastFrame > 200) ? now : lastFrame + FRAME_MS;
    updateFace(now);
    if (!asleep) {
      render(now);
      fpsFrames++;
    }
  }
  if (now - fpsLast >= 1000) { fpsValue = fpsFrames; fpsFrames = 0; fpsLast = now; }
}