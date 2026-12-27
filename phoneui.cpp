// phoneui.cpp - what the phone connection shows on the bot (message screen, QR screen)
// and the JSON the phone page reads. The web server itself is in phone.cpp.
#include "deskbot.h"
#include <WiFi.h>
#include <Preferences.h>
#include "qrcode.h"

// ---------------- PIN ----------------
static uint16_t pin = 0;

uint16_t phonePin() {
  if (!pin) {
    Preferences p;
    p.begin("phone", true); pin = p.getUShort("pin", 0); p.end();
    if (pin < 1000) phoneNewPin();
  }
  return pin;
}

void phoneNewPin() {
  pin = 1000 + (uint16_t)random(9000);
  Preferences p;
  p.begin("phone", false); p.putUShort("pin", pin); p.end();
  Serial.printf("phone: new PIN %u\n", pin);
}

// ---------------- Name (yours to change; kept in flash, survives updates and config reset) ----------------
static char name[25] = "";
const char* botName() {
  if (!name[0]) {
    Preferences p;
    p.begin("phone", true);
    String n = p.getString("name", BOT_NAME);
    p.end();
    strlcpy(name, n.c_str(), sizeof(name));
    if (!name[0]) strlcpy(name, BOT_NAME, sizeof(name));
  }
  return name;
}

bool setBotName(const char* n) {
  char clean[sizeof(name)]; int k = 0;
  while (*n == ' ') n++;
  for (; *n && k < (int)sizeof(clean) - 1; n++) if ((uint8_t)*n >= 32 && (uint8_t)*n < 127) clean[k++] = *n;
  while (k && clean[k - 1] == ' ') k--;
  clean[k] = 0;
  if (!k) return false;
  strlcpy(name, clean, sizeof(name));
  Preferences p;
  p.begin("phone", false); p.putString("name", name); p.end();
  Serial.printf("name: %s\n", name);
  return true;
}

static char url[48];
const char* phoneUrl() {
  String ip = WiFi.localIP().toString();
  if (cfg.phone_pin) snprintf(url, sizeof(url), "http://%s/?k=%u", ip.c_str(), phonePin());
  else               snprintf(url, sizeof(url), "http://%s/", ip.c_str());
  return url;
}

// ---------------- Message from the phone ----------------
static const int MSG_MAX = 80;
static char msgText[MSG_MAX + 1];
static bool msgOn = false, msgHold = false;
static uint32_t msgShowAt = 0, msgUntil = 0;

void showMessage(const char* text, int secs) {
  int n = 0;
  for (const char* s = text; *s && n < MSG_MAX; s++) {
    uint8_t c = (uint8_t)*s;
    if (c == '\n' || c == '\r' || c == '\t') c = ' ';
    if (c >= 32 && c < 127) msgText[n++] = (char)c;     // the bot's fonts are plain ASCII
  }
  while (n && msgText[n - 1] == ' ') n--;
  msgText[n] = 0;
  if (!n) return;
  uint32_t now = millis();
  if (bedRunning()) bedWakeNow();                          // a message gets it out of bed
  if (asleep) { asleep = false; u8g2.setPowerSave(0); }
  if (scene != SC_FACE) goScene(SC_FACE);
  lastInteraction = now;
  playReaction(E_SURPRISED, 900);                         // notices the message first
  msgOn = true;
  msgShowAt = now + 900;
  msgHold = secs <= 0;                                     // 0 = stays until you tap
  msgUntil = msgShowAt + (uint32_t)constrain(secs, 1, 600) * 1000UL;
  Serial.printf("message (%s): %s\n", msgHold ? "until tap" : "timed", msgText);
}

bool messageShowing(uint32_t now) {
  if (!msgOn) return false;
  if (!msgHold && now >= msgUntil) { msgOn = false; playReaction(E_HAPPY, 1500); return false; }
  return now >= msgShowAt;
}

bool messageDismiss() {
  if (!msgOn) return false;
  msgOn = false;
  playReaction(E_GRATEFUL, 1500);
  return true;
}

// word-wrap into lines that fit maxW pixels with the current font
static int wrap(const char* t, char lines[][MSG_MAX + 1], int maxLines, int maxW) {
  int count = 0;
  const char* p = t;
  while (*p && count < maxLines) {
    while (*p == ' ') p++;
    if (!*p) break;
    char* L = lines[count];
    int len = 0, lastSpace = -1;
    const char* lineStart = p;
    while (*p) {
      L[len] = *p; L[len + 1] = 0;
      if (u8g2.getStrWidth(L) > maxW) {
        if (lastSpace > 0) { len = lastSpace; p = lineStart + lastSpace; }   // break at the last space
        break;
      }
      if (*p == ' ') lastSpace = len;
      len++; p++;
    }
    L[len] = 0;
    while (len && L[len - 1] == ' ') L[--len] = 0;
    count++;
  }
  while (*p == ' ') p++;
  return *p ? -1 : count;                                  // -1 = did not fit
}

void drawMessageScreen(uint32_t now) {
  static const uint8_t* const FONTS[] = { u8g2_font_helvB18_tr, u8g2_font_helvB14_tf, u8g2_font_6x10_tf, u8g2_font_5x7_tf };
  static char lines[6][MSG_MAX + 1];
  u8g2.drawRFrame(0, 0, 128, 64, 6);
  for (uint8_t f = 0; f < COUNT_OF(FONTS); f++) {
    u8g2.setFont(FONTS[f]);
    int lh = u8g2.getAscent() - u8g2.getDescent() + 2;
    int maxLines = min(6, 58 / lh);
    int n = wrap(msgText, lines, maxLines, 118);
    if (n < 0 && f + 1 < COUNT_OF(FONTS)) continue;
    if (n < 0) n = maxLines;
    int y = (64 - n * lh) / 2 + u8g2.getAscent() + 1;
    for (int i = 0; i < n; i++, y += lh) u8g2.drawStr((128 - u8g2.getStrWidth(lines[i])) / 2, y, lines[i]);
    break;
  }
  if (msgHold && (now / 600) % 2) u8g2.drawDisc(121, 57, 1);   // small blink: waiting for your tap
}

// ---------------- QR screen (menu > Phone) ----------------
static uint8_t qrN = 0;
static uint8_t qrBits[33][33];

static void qrCopy(esp_qrcode_handle_t q) {
  qrN = (uint8_t)min(33, esp_qrcode_get_size(q));
  for (int y = 0; y < qrN; y++)
    for (int x = 0; x < qrN; x++) qrBits[y][x] = esp_qrcode_get_module(q, x, y);
}

void phoneScreenOpen() {
  qrN = 0;
  if (WiFi.status() != WL_CONNECTED) return;
  esp_qrcode_config_t c = { qrCopy, 3, ESP_QRCODE_ECC_LOW };
  if (esp_qrcode_generate(&c, phoneUrl()) != ESP_OK) qrN = 0;
  Serial.printf("phone: open %s\n", phoneUrl());
}

void drawPhoneScreen(uint32_t now) {
  (void)now;
  if (!qrN) {
    u8g2.setFont(u8g2_font_6x10_tf);
    u8g2.drawStr(10, 28, "Phone page needs");
    u8g2.drawStr(10, 40, "Wi-Fi first");
    return;
  }
  const int M = 2;                                         // 2 px per QR square
  int quiet = qrN <= 25 ? 2 : 1;                           // white border, in squares
  int tile = (qrN + 2 * quiet) * M;
  int x0 = 2, y0 = (64 - tile) / 2;
  u8g2.drawBox(x0, y0, tile, tile);                        // white tile, black squares: normal QR colours
  u8g2.setDrawColor(0);
  for (int y = 0; y < qrN; y++)
    for (int x = 0; x < qrN; x++)
      if (qrBits[y][x]) u8g2.drawBox(x0 + (x + quiet) * M, y0 + (y + quiet) * M, M, M);
  u8g2.setDrawColor(1);

  int tx = x0 + tile + 5;
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(tx, 13, "Scan to");
  u8g2.drawStr(tx, 24, "control");
  u8g2.setFont(u8g2_font_4x6_tf);
  u8g2.drawStr(tx, 35, "or open:");
  String ip = WiFi.localIP().toString();
  u8g2.drawStr(tx, 42, ip.c_str());
  u8g2.drawStr(tx, 49, HOSTNAME ".local");
  if (cfg.phone_pin) {
    char b[12]; snprintf(b, sizeof(b), "PIN %u", phonePin());
    u8g2.setFont(u8g2_font_6x10_tf);
    u8g2.drawStr(tx, 60, b);
  }
}

// ---------------- JSON for the page ----------------
static const char* const WEATHER_WORDS[] = { "clear", "cloudy", "fog", "rain", "storm", "snow", "hot" };

void stateJson(JBuf& j) {
  uint32_t now = millis();
  j.raw("{");
  j.kv("name", botName());
  j.kv("ver", FW_VERSION);
  j.kv("mood", MOOD_NAMES[mood]);
  j.kv("expr", EXPRS[shownExpr].name);
  j.kv("mode", MODE_NAMES[mode]);
  j.kv("act", actName());
  j.kv("actk", skyRunning() ? skyName() : moodActRunning() ? moodActKind() : catRunning() ? catVisitName() : "");
  j.kv("actp", (long)actProgress());
  j.kv("you", userMoodName());
  j.kv("youm", userMoodMinutesLeft());
  j.kb("asleep", asleep);
  j.kb("msg", msgOn);
  j.kv("energy", (long)energy); j.kv("social", (long)social); j.kv("fun", (long)fun);
  j.kv("days", (long)daysTogether);
  j.kv("rssi", (long)WiFi.RSSI());
  j.kv("up", (long)(now / 1000));
  struct tm ti;
  char tb[8] = "--:--";
  if (nowTm(ti)) snprintf(tb, sizeof(tb), "%02d:%02d", ti.tm_hour, ti.tm_min);
  j.kv("time", tb);
  j.key("weather"); j.raw("{");
  j.kb("ok", weather.valid);
  j.kv("t", (long)lroundf(weather.tempC));
  j.kv("k", weather.valid ? WEATHER_WORDS[weather.cat] : "");
  if (weather.valid) weatherJsonMore(j);
  j.raw("}");
  gameJson(j);
  j.key("music"); j.raw("{");
  j.kb("on", spotifyPlaying());
  j.kb("set", spotifyConfigured());
  j.kv("t", spotifyPlaying() ? spotifyTitle() : "");
  j.kv("a", spotifyPlaying() ? spotifyArtist() : "");
  j.kv("err", spotifyIssue());
  j.raw("}");
  j.raw("}");
}

void infoJson(JBuf& j) {
  j.raw("{");
  j.kv("name", botName());
  j.kv("cat", catName());
  j.kv("ver", FW_VERSION);
  j.kv("max", (long)MSG_MAX);
  j.key("moods"); j.raw("[");
  for (int i = 0; i < MOOD_COUNT; i++) { j.sep(); j.str(MOOD_NAMES[i]); }
  j.raw("]");
  j.key("exprs"); j.raw("[");
  for (int i = 0; i < E_COUNT; i++) { j.sep(); j.str(EXPRS[i].name); }
  j.raw("]");
  routineJson(j);
  j.key("settings"); settingsJson(j);
  j.raw("}");
}
