// wxcard.cpp - the weather screen.
//   ┌──────────────────────────────┐
//   │ (icon)  31°     H33 L24      │   big icon + temperature, today's high / low
//   │ feels 34 · 62%  rain 40%     │   feels-like, humidity, today's highest rain chance
//   │                 ↑06:31 ↓18:02│   sunrise / sunset
//   │──────────────────────────────│
//   │ 12   14   16   18   20   22  │   the next 12 hours, every 2 hours:
//   │ ☁    ☁    🌧   🌧   ☁    ☾   │   hour, little icon, temperature (rain chance when 20%+)
//   │ 31°  32°  29°  27°  26°  25° │
//   └──────────────────────────────┘
// Shown: from the menu ("Weather"), from the phone ("Show on the bot"), once in the morning when
// you first arrive (after the greeting), and when rain is likely within the hour while you're around
// (then the right side says "Rain soon" with the time and chance). A tap closes it.
// Commands: weather show
#include "deskbot.h"

static uint32_t shownAt = 0, showUntil = 0, lastRainWarn = 0, nextCheck = 0, morningPending = 0;
static uint8_t reason = WXR_ASKED;
static int lastMorningDay = -1;
static const uint16_t SLIDE_MS = 250;

void weatherCardShow(uint32_t ms, uint8_t why) {
  if (!weather.valid) { Serial.println("weather: nothing fetched yet"); return; }
  uint32_t now = millis();
  shownAt = now; showUntil = now + ms; reason = why;
  Serial.printf("weather card (%s)\n", why == WXR_RAIN ? "rain soon" : why == WXR_MORNING ? "morning" : "asked");
}
bool weatherCardShowing(uint32_t now) { return now < showUntil; }
bool weatherCardDismiss() {
  uint32_t now = millis();
  if (now >= showUntil) return false;
  if (now + SLIDE_MS < showUntil) showUntil = now + SLIDE_MS;
  return true;
}

// hours from now until rain is likely (60%+), looking at most `within` hours ahead; -1 = no
int weatherRainSoon(int within) {
  if (!weather.valid || !weather.hours) return -1;
  for (int i = 0; i < weather.hours && i <= within; i++) if (weather.hP[i] >= 60 || weather.hC[i] == W_RAIN || weather.hC[i] == W_STORM) {
    if (weather.hP[i] >= 50) return i;
  }
  return -1;
}

// ---------------- Icons (~26 x 22) ----------------
static void cloud(int x, int y, bool dark) {         // (x,y) = centre
  fillDisc(x - 6, y + 1, 5); fillDisc(x + 1, y - 2, 7); fillDisc(x + 8, y + 2, 4);
  fillRRect(x - 11, y + 2, 23, 6, 3);
  u8g2.setDrawColor(0);
  fillDisc(x - 6, y + 1, 4); fillDisc(x + 1, y - 2, 6); fillDisc(x + 8, y + 2, 3);
  fillRRect(x - 10, y + 3, 21, 4, 2);
  u8g2.setDrawColor(1);
  if (dark) for (int yy = y - 5; yy <= y + 5; yy += 2) for (int xx = x - 9 + (yy & 2); xx <= x + 9; xx += 4) clipPx(xx, yy);
}
static void sun(int x, int y, int r, int ray) {
  fillDisc(x, y, r);
  for (int i = 0; i < 8; i++) {
    float a = i * PI / 4;
    clipLine(x + (int)lroundf((r + 2) * cosf(a)), y + (int)lroundf((r + 2) * sinf(a)),
             x + (int)lroundf((r + 2 + ray) * cosf(a)), y + (int)lroundf((r + 2 + ray) * sinf(a)));
  }
}
static void moon(int x, int y) {
  fillDisc(x, y, 7);
  u8g2.setDrawColor(0); fillDisc(x + 4, y - 3, 6); u8g2.setDrawColor(1);
}
static void bigIcon(int x, int y, uint8_t kind, bool day) {   // (x,y) = centre
  switch (kind) {
    case W_HOT:   sun(x, y, 6, 4); break;
    case W_CLEAR: if (day) sun(x, y, 5, 3); else moon(x, y); break;
    case W_RAIN:
      cloud(x, y - 3, false);
      for (int i = 0; i < 4; i++) clipLine(x - 7 + i * 5, y + 7, x - 8 + i * 5, y + 10);
      break;
    case W_STORM:
      cloud(x, y - 3, true);
      clipLine(x + 1, y + 5, x - 3, y + 9); clipLine(x - 3, y + 9, x + 1, y + 9); clipLine(x + 1, y + 9, x - 2, y + 13);
      break;
    case W_FOG:
      for (int i = 0; i < 4; i++) clipSpan(x - 11 + (i % 2) * 3, x + 10 - ((i + 1) % 2) * 3, y - 6 + i * 4);
      break;
    default:                                         // cloudy: sun (or moon) behind a cloud
      if (day) sun(x + 6, y - 5, 3, 2); else moon(x + 6, y - 5);
      cloud(x - 1, y + 1, false);
      break;
  }
}

static void degree(int x, int y) { u8g2.drawCircle(x, y, 1); }

static void arrowUp(int x, int y)   { clipPx(x, y - 3); clipSpan(x - 1, x + 1, y - 2); clipPx(x, y - 1); clipPx(x, y); }
static void arrowDown(int x, int y) { clipPx(x, y - 3); clipPx(x, y - 2); clipSpan(x - 1, x + 1, y - 1); clipPx(x, y); }

// ---------------- The screen ----------------
void drawWeatherCard(uint32_t now) {
  uint32_t t = now - shownAt;
  int ox = 0;                                        // slides in from the right, out to the left
  if (t < SLIDE_MS) ox = (int)(128 * (1 - (float)t / SLIDE_MS));
  else if (showUntil - now < SLIDE_MS) ox = -(int)(128 * (1 - (float)(showUntil - now) / SLIDE_MS));
  char b[24];
  uint8_t kind = weather.tempC >= 35 ? W_HOT : weather.cat;
  bigIcon(15 + ox, 13, kind, weather.isDay);

  u8g2.setFont(u8g2_font_logisoso18_tn);
  snprintf(b, sizeof b, "%d", (int)lroundf(weather.tempC));
  u8g2.drawStr(32 + ox, 22, b);
  degree(34 + ox + u8g2.getStrWidth(b), 6);
  u8g2.setFont(u8g2_font_4x6_tf);
  snprintf(b, sizeof b, "feels %d", (int)lroundf(weather.feelsC));
  u8g2.drawStr(32 + ox, 30, b);
  degree(35 + ox + u8g2.getStrWidth(b), 26);

  int rx = 82 + ox;
  if (reason == WXR_RAIN) {
    int h = weatherRainSoon(2);
    u8g2.drawBox(rx - 2, 0, 48, 10);
    u8g2.setDrawColor(0); u8g2.setFont(u8g2_font_5x7_tf); u8g2.drawStr(rx, 8, "Rain soon"); u8g2.setDrawColor(1);
    u8g2.setFont(u8g2_font_5x7_tf);
    if (h >= 0) {
      snprintf(b, sizeof b, "~%02d:00", (weather.firstHour + h) % 24); u8g2.drawStr(rx, 19, b);
      u8g2.setFont(u8g2_font_4x6_tf);
      snprintf(b, sizeof b, "chance %u%%", weather.hP[h]); u8g2.drawStr(rx, 28, b);
    }
  } else {
    u8g2.setFont(u8g2_font_5x7_tf);
    snprintf(b, sizeof b, "H%d L%d", (int)lroundf(weather.hiC), (int)lroundf(weather.loC));
    u8g2.drawStr(rx, 8, b);
    snprintf(b, sizeof b, "rain %u%%", weather.rainMax);
    u8g2.drawStr(rx, 17, b);
    u8g2.setFont(u8g2_font_4x6_tf);
    if ((now / 3000) % 2 == 0 || weather.sunriseMin < 0) {           // takes turns: humidity / sun times
      snprintf(b, sizeof b, "humidity %u%%", weather.humidity); u8g2.drawStr(rx, 27, b);
    } else {
      arrowUp(rx + 1, 26);
      snprintf(b, sizeof b, "%02d:%02d", weather.sunriseMin / 60, weather.sunriseMin % 60); u8g2.drawStr(rx + 4, 27, b);
      arrowDown(rx + 25, 26);
      snprintf(b, sizeof b, "%02d:%02d", weather.sunsetMin / 60, weather.sunsetMin % 60); u8g2.drawStr(rx + 28, 27, b);
    }
  }

  for (int x = 2; x < 126; x += 2) clipPx(x + ox, 34);   // dotted line

  // the next hours, every 2 hours
  for (int k = 0; k < 6; k++) {
    int i = k * 2;
    if (i >= weather.hours) break;
    int cx = 11 + k * 21 + ox;
    int hr = (weather.firstHour + i) % 24;
    u8g2.setFont(u8g2_font_4x6_tf);
    snprintf(b, sizeof b, i == 0 ? "now" : "%02d", hr);
    u8g2.drawStr(cx - u8g2.getStrWidth(b) / 2, 41, b);
    bool day = weather.sunriseMin < 0 || (hr * 60 >= weather.sunriseMin && hr * 60 < weather.sunsetMin);
    uint8_t c = weather.hC[i];
    if (c == W_CLEAR && !day) {                       // a small crescent moon
      fillDisc(cx - 1, 47, 4); u8g2.setDrawColor(0); fillDisc(cx + 1, 46, 3); u8g2.setDrawColor(1);
    } else drawWeatherIcon(cx - 5, 43, c);
    u8g2.setFont(u8g2_font_5x7_tf);
    snprintf(b, sizeof b, "%d", weather.hT[i]);
    int w = u8g2.getStrWidth(b);
    u8g2.drawStr(cx - w / 2 - 1, 58, b);
    degree(cx + w / 2 + 1, 52);
    if (weather.hP[i] >= 20) {
      u8g2.setFont(u8g2_font_4x6_tf);
      snprintf(b, sizeof b, "%u%%", weather.hP[i]);
      u8g2.drawStr(cx - u8g2.getStrWidth(b) / 2, 63, b);
    }
  }
}

// ---------------- When it shows by itself ----------------
// called when the bot greets you; the first greeting of the morning brings the weather after it
void weatherCardMorning(uint32_t now) {
  struct tm ti;
  if (!cfg.wx_tell || !nowTm(ti) || ti.tm_hour < 5 || ti.tm_hour >= 12 || ti.tm_yday == lastMorningDay) return;
  lastMorningDay = ti.tm_yday;
  morningPending = now;
}

void weatherCardTick(uint32_t now) {
  bool free = scene == SC_FACE && mode == MODE_FACE && !actRunning() && !asleep && !portalActive &&
              !messageShowing(now) && now >= showUntil;
  if (morningPending && free && now - morningPending > 1500) {
    morningPending = 0;
    weatherCardShow(8000, WXR_MORNING);
    return;
  }
  if (morningPending && now - morningPending > 10UL * 60000UL) morningPending = 0;
  if (now < nextCheck) return;
  nextCheck = now + 60000;
  // rain likely within the hour, it isn't raining now, you're around, not at night: tell once per 3 h
  if (!cfg.wx_tell || !weather.valid || weather.cat == W_RAIN || weather.cat == W_STORM) return;
  if (attention == AT_NIGHT || inQuiet() || now - lastInteraction > 45UL * 60000UL) return;
  if (lastRainWarn && now - lastRainWarn < 3UL * 3600000UL) return;
  if (weatherRainSoon(1) < 0 || !free) return;
  lastRainWarn = now;
  weatherCardShow(10000, WXR_RAIN);
  reactionUntil = 0;
}

// extra fields for the phone page (inside the "weather" object)
void weatherJsonMore(JBuf& j) {
  j.kv("feels", (long)lroundf(weather.feelsC));
  j.kv("hum", (long)weather.humidity);
  j.kv("hi", (long)lroundf(weather.hiC)); j.kv("lo", (long)lroundf(weather.loC));
  j.kv("rmax", (long)weather.rainMax);
  j.kv("sr", (long)weather.sunriseMin); j.kv("ss", (long)weather.sunsetMin);
  j.kv("fh", (long)weather.firstHour);
  j.kv("soon", (long)weatherRainSoon(2));
  j.kb("day", weather.isDay);
  j.key("h"); j.raw("[");
  for (int i = 0; i < weather.hours; i++) {
    char c[24]; snprintf(c, sizeof c, "%s[%d,%u,%u]", i ? "," : "", weather.hT[i], weather.hP[i], weather.hC[i]);
    j.raw(c);
  }
  j.raw("]");
}
