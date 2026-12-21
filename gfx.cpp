// gfx.cpp - math helpers and drawing primitives (no state of their own)
#include "deskbot.h"

U8G2_SSD1309_128X64_NONAME0_F_4W_HW_SPI u8g2(U8G2_R0, PIN_CS, PIN_DC, PIN_RST);

// ---------------- Math ----------------
float clamp01(float x) { return x < 0 ? 0 : (x > 1 ? 1 : x); }
float lerpf(float a, float b, float t) { return a + (b - a) * t; }
float approach(float c, float t, float k) { return c + (t - c) * k; }
float easeOut(float t) { t = clamp01(t); return 1 - (1 - t) * (1 - t) * (1 - t); }
float easeOutBack(float t) {
  t = clamp01(t);
  const float c1 = 1.70158f, c3 = c1 + 1;
  return 1 + c3 * powf(t - 1, 3) + c1 * powf(t - 1, 2);
}

// ---------------- Primitives ----------------
// Arc around (cx,cy). Angles in degrees: 0 = up, clockwise.
void drawArc(float cx, float cy, float r, float a0, float a1) {
  if (r < 1) return;
  float step = 57.3f / r;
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

void drawBlush(int cx, int cy) {
  if (cx - 7 < 0 || cx + 8 > 127 || cy - 2 < 0 || cy + 3 > 63) return;
  for (int i = -1; i <= 1; i++) {
    int x = cx + i * 5;
    u8g2.drawLine(x - 1, cy + 2, x + 2, cy - 1);
  }
}

void drawTear(int x, int y) {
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

void drawVein(float cx, float cy, float k) {
  float d = 4 * k, r = 3.5f * k;
  const int8_t sx[4] = { 1, -1, -1, 1 }, sy[4] = { -1, -1, 1, 1 };
  const float facing[4] = { 225, 135, 45, 315 };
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

static void rotPt(float lx, float ly, float px, float py, float c, float s, int& x, int& y) {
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
  u8g2.drawTriangle(ax, ay, bx, by, cx2, cy2);
  u8g2.drawTriangle(ax, ay, cx2, cy2, dx2, dy2);
  rotPt(0, -38, px, py, c, s, x, y);
  u8g2.drawDisc(x, y, 11);
  const int8_t tx[4] = { -9, -3, 3, 9 }, ty[4] = { -50, -54, -54, -50 };
  for (int i = 0; i < 4; i++) {
    int a, b;
    rotPt(tx[i], ty[i], px, py, c, s, a, b);
    u8g2.drawDisc(a, b, 3);
  }
  u8g2.setDrawColor(0);
  rotPt(0, -36, px, py, c, s, x, y);
  u8g2.drawFilledEllipse(x, y, 5, 4);
  u8g2.setDrawColor(1);
}

void drawHiBubble(int x, int y, const char* text) {
  u8g2.setFont(u8g2_font_helvB10_tf);
  int w = u8g2.getStrWidth(text) + 10, h = 16;
  if (x + w > 94) x = max(0, 94 - w);                // keep clear of the paw
  u8g2.drawRFrame(x, y, w, h, 4);
  u8g2.drawStr(x + 5, y + 13, text);
  u8g2.drawLine(x + w - 1, y + h - 5, x + w + 6, y + h - 1);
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
