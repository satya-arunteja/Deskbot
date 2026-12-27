// clockface.cpp - time helpers, clock face, attention states and dimming
#include "deskbot.h"

const char* const ATTN_NAMES[] = { "active", "idle", "clock", "night" };

uint32_t lastInteraction = 0;
Attn attention = AT_ACTIVE;
float clockK = 0;
uint32_t clockShowUntil = 0, chimeUntil = 0, nextPeek = 0;
float contrastNow = 255;
uint8_t contrastSent = 255;
bool forceNight = false;

// ---------------- Time helpers ----------------
bool timeValid() { return time(nullptr) > 1700000000; }

bool nowTm(struct tm& ti) {
  if (!timeValid()) return false;
  time_t t = time(nullptr);
  localtime_r(&t, &ti);
  return true;
}

bool isNight() {
  if (forceNight) return true;
  struct tm ti;
  if (!nowTm(ti)) return false;
  return inHourWindow(ti.tm_hour, cfg.night_on, cfg.night_off);
}

int displayHour(const struct tm& ti) {
  if (cfg.clock_24h) return ti.tm_hour;
  int h = ti.tm_hour % 12;
  return h == 0 ? 12 : h;
}

// ---------------- Clock face ----------------
void drawClock(int yOff, uint32_t now) {
  struct tm ti;
  if (!nowTm(ti)) return;
  int sx = (ti.tm_min % 5) - 2;
  int sy = ((ti.tm_min / 5) % 3) - 1;
  char buf[20];

  strftime(buf, sizeof(buf), "%a %d %b", &ti);
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(3 + sx, 10 + sy + yOff, buf);
  if (weather.valid) {                               // small weather icon + temperature
    drawWeatherIcon(66 + sx, 2 + sy + yOff, weather.tempC >= 35 ? W_HOT : weather.cat);
    snprintf(buf, sizeof(buf), "%d\xC2\xB0", (int)roundf(weather.tempC));
    u8g2.drawUTF8(78 + sx, 10 + sy + yOff, buf);
  }

  int eh = blinking ? 2 : 6;
  for (int i = 0; i < 2; i++) {
    int ex = 104 + i * 12 + sx, ey = 3 + sy + yOff + (6 - eh) / 2;
    if (eh > 4) u8g2.drawRBox(ex, ey, 8, eh, 2);
    else        u8g2.drawBox(ex, ey, 8, eh);
  }

  char hh[4], mm[4];
  snprintf(hh, sizeof(hh), cfg.clock_24h ? "%02d" : "%d", displayHour(ti));
  snprintf(mm, sizeof(mm), "%02d", ti.tm_min);
  u8g2.setFont(u8g2_font_logisoso32_tn);
  int wH = u8g2.getStrWidth(hh), wC = u8g2.getStrWidth(":"), wM = u8g2.getStrWidth(mm);
  int total = wH + wC + wM + 3 + 13;
  int x = (128 - total) / 2 + sx;
  int base = 47 + sy + yOff;
  u8g2.drawStr(x, base, hh);
  if (ti.tm_sec % 2 == 0) u8g2.drawStr(x + wH, base, ":");
  u8g2.drawStr(x + wH + wC, base, mm);

  int rx = x + wH + wC + wM + 3;
  u8g2.setFont(u8g2_font_6x10_tf);
  snprintf(buf, sizeof(buf), "%02d", ti.tm_sec);
  u8g2.drawStr(rx, base - 22, buf);
  if (!cfg.clock_24h) u8g2.drawStr(rx, base, ti.tm_hour < 12 ? "AM" : "PM");

  int by = 56 + sy + yOff;
  for (int i = 0; i <= 118; i += 20) u8g2.drawPixel(5 + sx + i, by + 3);
  u8g2.drawBox(5 + sx, by, (118 * ti.tm_sec) / 59, 2);

  if (now < chimeUntil) {
    int s = 1 + (int)(3 * fabsf(sinf(now * 0.008f)));
    drawSparkle(x - 6, base - 26, s);
    drawSparkle(x + wH + wC + wM / 2, base - 36, s);
  }
}

void drawMiniTime() {
  struct tm ti;
  if (!nowTm(ti)) return;
  char buf[8];
  snprintf(buf, sizeof(buf), cfg.clock_24h ? "%02d:%02d" : "%d:%02d", displayHour(ti), ti.tm_min);
  u8g2.setFont(u8g2_font_5x7_tf);
  u8g2.drawStr(4 + (ti.tm_min % 5) * 2, 8, buf);
}

// ---------------- Attention + dimming ----------------
static Attn computeAttention(uint32_t now) {
  uint32_t idle = now - lastInteraction;
  if (idle < (uint32_t)cfg.idle_s * 1000UL) return AT_ACTIVE;
  if (isNight()) return AT_NIGHT;
  if (idle >= (uint32_t)cfg.clock_s * 1000UL && timeValid()) return AT_CLOCK;
  return AT_IDLE;
}

void updateAttention(uint32_t now) {
  uint8_t modeBright = activityBrightness();
  if (modeBright) {                                  // in a menu, timer or game: stay awake
    attention = AT_ACTIVE;
    clockK = 0;
    contrastNow = approach(contrastNow, modeBright, modeBright > contrastNow ? 0.3f : 0.04f);
    uint8_t c = (uint8_t)(contrastNow + 0.5f);
    if (c != contrastSent) { u8g2.setContrast(c); contrastSent = c; }
    return;
  }
  Attn a = computeAttention(now);
  if (a != attention) {
    Serial.printf("attention: %s\n", ATTN_NAMES[a]);
    if (a == AT_IDLE) nextPeek = now + (uint32_t)cfg.peek_s * 1000UL;
    attention = a;
  }

  if (attention == AT_IDLE && timeValid() && now >= nextPeek) {
    clockShowUntil = now + PEEK_MS;
    nextPeek = now + (uint32_t)cfg.peek_s * 1000UL;
  }

  static int lastChimeHour = -1;
  struct tm ti;
  if (nowTm(ti) && ti.tm_min == 0 && ti.tm_hour != lastChimeHour) {
    lastChimeHour = ti.tm_hour;
    if (cfg.chime && !inQuiet() && (attention == AT_IDLE || attention == AT_CLOCK)) {
      chimeUntil = now + CHIME_MS;
      clockShowUntil = now + CHIME_MS;
      Serial.println("clock: hourly chime");
    }
  }

  bool wantClock = timeValid() && attention != AT_NIGHT && now >= seekUntil && !actRunning() &&
                   (attention == AT_CLOCK || now < clockShowUntil);
  float step = frameMs() / 600.0f;
  clockK = wantClock ? fminf(1.0f, clockK + step) : fmaxf(0.0f, clockK - step);

  uint8_t target = cfg.bright;
  if (attention == AT_ACTIVE && isEvening()) target = max(1, (int)cfg.bright * 80 / 100);   // calmer evenings
  if (attention == AT_IDLE)  target = cfg.bright_idle;
  if (attention == AT_CLOCK) target = cfg.bright_clock;
  if (attention == AT_NIGHT) target = now - lastInteraction < 20000 ? cfg.bright_idle : cfg.bright_night;   // readable right after you interact
  if (routineDozing()) target = min(target, (uint8_t)max(cfg.bright_night, (int32_t)8));   // dozing: dim
  if ((now < chimeUntil || now < seekUntil) && target < cfg.bright_idle) target = cfg.bright_idle;
  uint8_t bb = bedBrightness();
  if (bb) target = bb;                               // in bed: dim
  contrastNow = approach(contrastNow, target, target > contrastNow ? 0.3f : 0.04f);
  uint8_t c = (uint8_t)(contrastNow + 0.5f);
  if (c != contrastSent) { u8g2.setContrast(c); contrastSent = c; }
}
