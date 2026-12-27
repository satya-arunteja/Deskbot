// weather.cpp - weather + sunrise/sunset from Open-Meteo (free, no API key).
// Location comes only from WEATHER_LAT / WEATHER_LON in secrets.h and is never printed.
#include "deskbot.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>

Weather weather = { false, 0, W_CLEAR, true, -1, -1, 0 };
static uint32_t nextMoment = 0, weatherFxUntil = 0;
static uint8_t weatherFxKind = W_CLEAR;
static bool fetchNow = true;

// one HTTPS connection at a time across the bot (each needs ~40-50 KB of memory while open)
static SemaphoreHandle_t httpsMx = nullptr;
void httpsInit() { if (!httpsMx) httpsMx = xSemaphoreCreateMutex(); }
bool httpsTake(uint32_t ms) { return httpsMx && xSemaphoreTake(httpsMx, pdMS_TO_TICKS(ms)) == pdTRUE; }
void httpsGive() { if (httpsMx) xSemaphoreGive(httpsMx); }

bool weatherConfigured() { return strlen(WEATHER_LAT) > 0 && strlen(WEATHER_LON) > 0; }

const char* weatherName(uint8_t c) {
  switch (c) {
    case W_CLEAR: return "clear"; case W_CLOUDY: return "cloudy"; case W_FOG: return "fog";
    case W_RAIN: return "rain";   case W_STORM: return "storm";   case W_SNOW: return "snow";
    default: return "?";
  }
}

static uint8_t categoryFromCode(int code) {
  if (code <= 1) return W_CLEAR;
  if (code <= 3) return W_CLOUDY;
  if (code == 45 || code == 48) return W_FOG;
  if (code >= 95) return W_STORM;
  if ((code >= 71 && code <= 77) || code == 85 || code == 86) return W_SNOW;
  return W_RAIN;
}

// find  "key":<number>  after position 'from'
static bool jsonNumber(const String& s, int from, const char* key, float& out) {
  String k = String("\"") + key + "\":";
  int i = s.indexOf(k, from);
  if (i < 0) return false;
  out = s.substring(i + k.length()).toFloat();
  return true;
}

// read  "key":[n,n,n,...]  after 'from' into out[], up to max values; returns how many
static int jsonArray(const String& s, int from, const char* key, float* out, int max) {
  String k = String("\"") + key + "\":[";
  int i = s.indexOf(k, from);
  if (i < 0) return 0;
  i += k.length();
  int n = 0;
  while (n < max && i < (int)s.length() && s[i] != ']') {
    out[n++] = s.substring(i).toFloat();            // "null" reads as 0
    int c = s.indexOf(',', i), e = s.indexOf(']', i);
    if (c < 0 || (e >= 0 && e < c)) break;
    i = c + 1;
  }
  return n;
}

// find  "key":["....THH:MM"  after 'from'; returns minutes after midnight
static int jsonTimeOfDay(const String& s, int from, const char* key) {
  String k = String("\"") + key + "\":[\"";
  int i = s.indexOf(k, from);
  if (i < 0) return -1;
  int t = s.indexOf('T', i + k.length());
  if (t < 0) return -1;
  return s.substring(t + 1, t + 3).toInt() * 60 + s.substring(t + 4, t + 6).toInt();
}

// ---- PARSE-BEGIN (tested on PC with a sample response) ----
// read the Open-Meteo answer into `weather`; false if the main part is missing
bool parseWeather(const String& body) {
  int cur = body.indexOf("\"current\":{");
  int day = body.indexOf("\"daily\":{");
  float temp, wcode, isDay;
  if (cur >= 0 && jsonNumber(body, cur, "temperature_2m", temp) &&
      jsonNumber(body, cur, "weather_code", wcode) && jsonNumber(body, cur, "is_day", isDay)) {
    weather.tempC = temp;
    weather.cat = categoryFromCode((int)wcode);
    weather.isDay = isDay > 0.5f;
    float v;
    if (jsonNumber(body, cur, "apparent_temperature", v)) weather.feelsC = v;
    if (jsonNumber(body, cur, "relative_humidity_2m", v)) weather.humidity = (uint8_t)v;
    if (day >= 0) {
      weather.sunriseMin = jsonTimeOfDay(body, day, "sunrise");
      weather.sunsetMin  = jsonTimeOfDay(body, day, "sunset");
      float a[1];
      if (jsonArray(body, day, "temperature_2m_max", a, 1)) weather.hiC = a[0];
      if (jsonArray(body, day, "temperature_2m_min", a, 1)) weather.loC = a[0];
      if (jsonArray(body, day, "precipitation_probability_max", a, 1)) weather.rainMax = (uint8_t)a[0];
    }
    int hr = body.indexOf("\"hourly\":{");
    if (hr >= 0) {
      float t[WX_HOURS], p[WX_HOURS], c[WX_HOURS];
      int n = jsonArray(body, hr, "temperature_2m", t, WX_HOURS);
      int np = jsonArray(body, hr, "precipitation_probability", p, WX_HOURS);
      int nc = jsonArray(body, hr, "weather_code", c, WX_HOURS);
      n = min(n, min(np, nc));
      int first = jsonTimeOfDay(body, hr, "time");
      for (int i = 0; i < n; i++) {
        weather.hT[i] = (int8_t)lroundf(t[i]); weather.hP[i] = (uint8_t)p[i]; weather.hC[i] = categoryFromCode((int)c[i]);
      }
      weather.hours = n; weather.firstHour = first >= 0 ? first / 60 : 0;
    }
    weather.fetchedAt = millis();
    weather.valid = true;
    Serial.printf("weather: %.0f C (feels %.0f), %s, high %.0f low %.0f, rain up to %u%%, %u hours ahead\n",
                  weather.tempC, weather.feelsC, weatherName(weather.cat), weather.hiC, weather.loC,
                  weather.rainMax, weather.hours);
  }
  return weather.valid;
}
// ---- PARSE-END ----

static void fetchWeather() {
  String url = String("https://api.open-meteo.com/v1/forecast?latitude=") + WEATHER_LAT +
               "&longitude=" + WEATHER_LON +
               "&current=temperature_2m,apparent_temperature,relative_humidity_2m,weather_code,is_day"
               "&hourly=temperature_2m,precipitation_probability,weather_code&forecast_hours=" + String(WX_HOURS) +
               "&daily=sunrise,sunset,temperature_2m_max,temperature_2m_min,precipitation_probability_max"
               "&timezone=Asia%2FKolkata&forecast_days=1";
  WiFiClientSecure client;
  client.setInsecure();               // encrypted; certificate not checked (keeps it simple)
  HTTPClient http;
  HTTPS_SAFE(http);
  if (!http.begin(client, url)) return;
  int code = http.GET();
  if (code == 200) {
    if (!parseWeather(http.getString())) Serial.println("weather: answer not understood");
  } else {
    Serial.printf("weather: request failed (%d)\n", code);
  }
  http.end();
}

static void weatherTask(void*) {
  uint32_t last = 0;
  for (;;) {
    uint32_t every = (uint32_t)cfg.weather_min * 60000UL;
    if (cfg.weather && weatherConfigured() && wifiUp && timeValid() &&
        (fetchNow || last == 0 || millis() - last > every)) {
      fetchNow = false;
      if (httpsTake(15000)) { markStage(ST_WEATHER); fetchWeather(); markStage(ST_RUN); httpsGive(); }
      last = millis();
    }
    vTaskDelay(pdMS_TO_TICKS(5000));
  }
}

void startWeather() {
  httpsInit();
  if (!weatherConfigured()) { Serial.println("weather: off (no WEATHER_LAT/LON in secrets.h)"); return; }
  xTaskCreatePinnedToCore(weatherTask, "weather", 10240, nullptr, tskIDLE_PRIORITY, nullptr, 0);   // lowest priority: never starves the watchdog
}

void weatherRefresh() { fetchNow = true; }

// minutes after midnight, now
static int minutesNow() {
  struct tm ti;
  if (!nowTm(ti)) return -1;
  return ti.tm_hour * 60 + ti.tm_min;
}

bool isEvening() {
  int m = minutesNow();
  if (m < 0) return false;
  int sunset = (weather.valid && weather.sunsetMin > 0) ? weather.sunsetMin : 18 * 60;
  return m >= sunset;
}

int sunriseMinutes() { return (weather.valid && weather.sunriseMin > 0) ? weather.sunriseMin : 6 * 60; }

// Every few minutes, while you're around, the bot "notices" the weather
void weatherTick(uint32_t now) {
  if (!weather.valid || !cfg.weather || scene != SC_FACE || mode != MODE_FACE || actRunning()) return;
  if (attention != AT_ACTIVE || now < reactionUntil || clockK > 0) return;
  if (nextMoment == 0) { nextMoment = now + random(60000, 180000); return; }
  if (now < nextMoment) return;
  nextMoment = now + random(240000, 480000);
  uint8_t kind = weather.cat;
  if (weather.tempC >= 35) kind = W_HOT;
  if (kind == W_CLEAR && !weather.isDay) return;      // nothing to say about a clear night
  static const ExprId RAINY[]  = { E_SIGH, E_POUT, E_CALM };
  static const ExprId HOT[]    = { E_SIGH, E_UNIMPRESSED, E_DROWSY };
  static const ExprId SUNNY[]  = { E_HAPPY, E_GRATEFUL, E_JOY };
  static const ExprId CLOUDY[] = { E_CALM, E_THINKING };
  static const ExprId STORMY[] = { E_SCARED, E_SURPRISED };
  static const ExprId FOGGY[]  = { E_CURIOUS, E_SKEPTICAL };
  ExprId e;
  switch (kind) {
    case W_RAIN:  e = pickExpr(RAINY, COUNT_OF(RAINY));   break;
    case W_HOT:   e = pickExpr(HOT, COUNT_OF(HOT));       break;
    case W_CLEAR: e = pickExpr(SUNNY, COUNT_OF(SUNNY));   break;
    case W_STORM: e = pickExpr(STORMY, COUNT_OF(STORMY)); break;
    case W_FOG:   e = pickExpr(FOGGY, COUNT_OF(FOGGY));   break;
    default:      e = pickExpr(CLOUDY, COUNT_OF(CLOUDY)); break;
  }
  playReaction(e, 4500);
  weatherFxKind = kind;
  weatherFxUntil = now + 4500;
  Serial.printf("weather moment: %s -> %s\n", kind == W_HOT ? "hot" : weatherName(kind), EXPRS[e].name);
}

// small icons, also used on the clock face
void drawWeatherIcon(int x, int y, uint8_t kind) {      // ~10x8 px, (x,y) = top-left
  switch (kind) {
    case W_CLEAR:
    case W_HOT:
      u8g2.drawCircle(x + 4, y + 4, 2);
      for (int a = 0; a < 360; a += 45) {
        float r = a * DEG_TO_RAD;
        u8g2.drawPixel(x + 4 + (int)roundf(4 * cosf(r)), y + 4 + (int)roundf(4 * sinf(r)));
      }
      break;
    case W_RAIN:
      u8g2.drawDisc(x + 3, y + 3, 2); u8g2.drawDisc(x + 6, y + 2, 3); u8g2.drawBox(x + 1, y + 3, 8, 2);
      u8g2.drawPixel(x + 2, y + 7); u8g2.drawPixel(x + 5, y + 8); u8g2.drawPixel(x + 8, y + 7);
      break;
    case W_STORM:
      u8g2.drawDisc(x + 3, y + 3, 2); u8g2.drawDisc(x + 6, y + 2, 3); u8g2.drawBox(x + 1, y + 3, 8, 2);
      u8g2.drawLine(x + 5, y + 5, x + 3, y + 8); u8g2.drawLine(x + 3, y + 8, x + 6, y + 8);
      break;
    case W_FOG:
      for (int i = 0; i < 3; i++) u8g2.drawHLine(x + (i % 2), y + 2 + i * 3, 9);
      break;
    default:                                              // cloudy
      u8g2.drawDisc(x + 3, y + 4, 2); u8g2.drawDisc(x + 6, y + 3, 3); u8g2.drawBox(x + 1, y + 4, 8, 3);
      break;
  }
}

void drawWeatherFx(uint32_t now) {
  if (now >= weatherFxUntil) return;
  switch (weatherFxKind) {
    case W_RAIN:
    case W_STORM:
      for (int i = 0; i < 14; i++) {                    // falling raindrops
        int x = (i * 37 + 11) % 128;
        int y = (int)((now / 12 + i * 23) % 72) - 8;
        if (y >= 0 && y < 60) u8g2.drawVLine(x, y, 3);
      }
      if (weatherFxKind == W_STORM && (now / 120) % 9 == 0) {   // lightning flash
        u8g2.drawLine(100, 0, 94, 10); u8g2.drawLine(94, 10, 100, 10); u8g2.drawLine(100, 10, 92, 22);
      }
      break;
    case W_HOT:
      for (int i = 0; i < 3; i++) {                     // heat waves
        int x = 30 + i * 30, y = 56 - (int)((now / 40 + i * 7) % 10);
        u8g2.drawPixel(x, y); u8g2.drawPixel(x + 1, y - 1); u8g2.drawPixel(x + 2, y); u8g2.drawPixel(x + 3, y + 1);
      }
      drawTear(110, 14 + (now / 150) % 6);
      break;
    case W_CLEAR:
      drawWeatherIcon(4, 2, W_CLEAR);
      break;
    case W_FOG:
      for (int i = 0; i < 3; i++) {
        int off = (int)((now / 60 + i * 20) % 40) - 20;
        u8g2.drawHLine(10 + off, 52 + i * 4, 40);
        u8g2.drawHLine(70 - off, 52 + i * 4, 40);
      }
      break;
    default:
      drawWeatherIcon((int)((now / 60) % 140) - 12, 2, W_CLOUDY);
      break;
  }
}
