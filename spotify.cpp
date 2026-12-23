// spotify.cpp - knows when your Spotify is playing, so the bot puts its headset on by itself.
// Uses Spotify's free Web API (Personal tier) with your own Premium account.
// Sign-in: Authorization Code with PKCE, done once on a laptop with tools/spotify_token.py, which prints
// SPOTIFY_CLIENT_ID and SPOTIFY_REFRESH_TOKEN for secrets.h (never committed). No client secret on the bot.
// Spotify sends a new refresh token on every renewal; the bot keeps the newest one in flash.
// Only one endpoint is used: GET /me/player/currently-playing (scope user-read-currently-playing).
// Song data is kept in memory only while it's shown, and never used for learning.
#include "deskbot.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <base64.h>
#include "spjson.h"

struct SpNow { bool valid, playing; char title[48], artist[32], id[24]; bool titleOk; uint32_t at; };
static SpNow spState = { false, false, "", "", "", false, 0 };
static portMUX_TYPE spMux = portMUX_INITIALIZER_UNLOCKED;
static volatile bool pollNow = true;
static int lastCode = 0;
static uint32_t retryAt = 0, backoff = 30000;
static bool stopped = false;                 // sign-in or quota problem: no more calls until "spotify now" or restart
static const char* issue = "";               // short reason, shown in "spotify" and on the phone page

static char accessTok[512] = "";
static uint32_t tokUntil = 0;
static String refreshTok;

bool spotifyConfigured() {
  return strlen(SPOTIFY_CLIENT_ID) > 0 && strlen(SPOTIFY_REFRESH_TOKEN) > 0;   // client secret not needed (PKCE)
}

// ---------------- Refresh token: secrets.h, or a newer one Spotify handed back (kept in flash) ----------------
static uint32_t hashStr(const char* s) { uint32_t h = 2166136261u; while (*s) { h ^= (uint8_t)*s++; h *= 16777619u; } return h; }

static void loadRefresh() {
  Preferences p;
  p.begin("spotify", true);
  uint32_t src = p.getULong("src", 0);
  String saved = p.getString("rt", "");
  p.end();
  // a token saved earlier only counts if it came from the same secrets.h token
  refreshTok = (src == hashStr(SPOTIFY_REFRESH_TOKEN) && saved.length() > 20) ? saved : String(SPOTIFY_REFRESH_TOKEN);
}

static void saveRefresh(const String& t) {
  refreshTok = t;
  Preferences p;
  p.begin("spotify", false);
  p.putULong("src", hashStr(SPOTIFY_REFRESH_TOKEN));
  p.putString("rt", t);
  p.end();
}

// pull "key":"value" out of a small JSON text
static String jsonStr(const String& s, const char* key) {
  String k = String("\"") + key + "\"";
  int i = s.indexOf(k);
  if (i < 0) return "";
  i = s.indexOf('"', s.indexOf(':', i + k.length()) + 1);
  int j = s.indexOf('"', i + 1);
  return (i < 0 || j < 0) ? "" : s.substring(i + 1, j);
}

static bool refreshAccess() {
  markStage(ST_SP_SIGNIN);
  WiFiClientSecure client; client.setInsecure();
  HTTPClient http; HTTPS_SAFE(http);
  if (!http.begin(client, "https://accounts.spotify.com/api/token")) return false;
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");
  String body = "grant_type=refresh_token&refresh_token=" + refreshTok;
  if (strlen(SPOTIFY_CLIENT_SECRET))        // older setup with a client secret still works
    http.addHeader("Authorization", "Basic " + base64::encode(String(SPOTIFY_CLIENT_ID) + ":" + SPOTIFY_CLIENT_SECRET));
  else
    body += String("&client_id=") + SPOTIFY_CLIENT_ID;
  int code = http.POST(body);
  lastCode = code;
  bool ok = false;
  if (code == 200) {
    String body = http.getString();
    String at = jsonStr(body, "access_token");
    String rt = jsonStr(body, "refresh_token");
    int ei = body.indexOf("\"expires_in\"");
    long exp = ei >= 0 ? body.substring(body.indexOf(':', ei) + 1).toInt() : 3600;
    if (at.length() > 20 && at.length() < sizeof(accessTok)) {
      strlcpy(accessTok, at.c_str(), sizeof(accessTok));
      tokUntil = millis() + (uint32_t)max(60L, exp - 60) * 1000UL;
      ok = true;
      if (rt.length() > 20 && rt != refreshTok) saveRefresh(rt);
      issue = "";
    }
  } else if (code == 400 || code == 401) {
    stopped = true;                          // the token was refused: retrying won't help
    issue = "sign in again (run tools/spotify_token.py)";
    Serial.printf("spotify: %s\n", issue);
  } else {
    Serial.printf("spotify: could not renew access (%d), will retry\n", code);
  }
  http.end();
  return ok;
}

// HTTPClient writes the reply here; the JSON reader looks at it one character at a time
class ParseSink : public Stream {
 public:
  SpJson json;
  size_t write(uint8_t c) override { json.feed((char)c); return 1; }
  size_t write(const uint8_t* b, size_t n) override {
    for (size_t i = 0; i < n; i++) json.feed((char)b[i]);
    vTaskDelay(1);                                   // a short pause after each block keeps the watchdog happy
    return n;
  }
  int available() override { return 0; }
  int read() override { return -1; }
  int peek() override { return -1; }
  void flush() override {}
};

static void setState(bool playing, const SpParsed* p) {
  taskENTER_CRITICAL(&spMux);
  spState.valid = true;
  spState.playing = playing;
  spState.at = millis();
  if (p) {
    strlcpy(spState.title, p->title, sizeof(spState.title));
    strlcpy(spState.artist, p->artist, sizeof(spState.artist));
    strlcpy(spState.id, p->id, sizeof(spState.id));
    spState.titleOk = p->title[0] && p->nonAscii * 10 <= (p->ascii + p->nonAscii) * 3;   // mostly plain letters
  }
  taskEXIT_CRITICAL(&spMux);
}

static void later() {                       // network or server trouble: wait longer each time (30 s .. 10 min)
  retryAt = millis() + backoff;
  backoff = min(backoff * 2, (uint32_t)600000);
}

static void pollPlaying() {
  if (!accessTok[0] || millis() > tokUntil) { if (!refreshAccess()) { if (!stopped) later(); return; } }
  markStage(ST_SP_CHECK);
  WiFiClientSecure client; client.setInsecure();
  HTTPClient http; HTTPS_SAFE(http);
  if (!http.begin(client, "https://api.spotify.com/v1/me/player/currently-playing?additional_types=episode")) return;
  http.addHeader("Authorization", String("Bearer ") + accessTok);
  const char* hdrs[] = { "Retry-After" };
  http.collectHeaders(hdrs, 1);
  int code = http.GET();
  lastCode = code;
  if (code == 200 || code == 204) { backoff = 30000; issue = ""; }
  if (code == 200) {
    ParseSink sink;
    http.writeToStream(&sink);
    const SpParsed& p = sink.json.out;
    bool playing = p.gotPlaying && p.playing && strcmp(p.type, "ad") != 0;
    setState(playing, &p);
  } else if (code == 204) {
    setState(false, nullptr);                         // nothing playing
  } else if (code == 401) {
    accessTok[0] = 0;                                 // expired: refresh on the next round
  } else if (code == 429) {
    String reply = http.getString();
    if (reply.indexOf("QUOTA_EXCEEDED") >= 0) {   // daily quota used up: stop, don't keep retrying
      stopped = true;
      issue = "Spotify quota used up - paused until restart";
    } else {
      long wait = http.header("Retry-After").toInt();
      retryAt = millis() + (uint32_t)constrain(wait, 30L, 600L) * 1000UL;
      issue = "Spotify asked to slow down";
    }
    Serial.printf("spotify: %s\n", issue);
  } else if (code == 403) {
    stopped = true;                              // not something a retry fixes
    issue = "not allowed (403): app owner needs Premium, or the account isn't the app's user";
    Serial.printf("spotify: %s\n", issue);
  } else {
    later();
    Serial.printf("spotify: request failed (%d), trying again later\n", code);
  }
  http.end();
}

static void spotifyTask(void*) {
  uint32_t last = 0;
  for (;;) {
    uint32_t every = (uint32_t)cfg.sp_poll * 1000UL;
    if (cfg.spotify && !stopped && wifiUp && timeValid() && millis() >= retryAt && (pollNow || millis() - last >= every)) {
      pollNow = false;
      if (httpsTake(15000)) { pollPlaying(); markStage(ST_RUN); httpsGive(); }
      last = millis();
    }
    vTaskDelay(pdMS_TO_TICKS(500));
  }
}

void startSpotify() {
  if (!spotifyConfigured()) { Serial.println("spotify: off (no SPOTIFY_* in secrets.h)"); return; }
  loadRefresh();
  httpsInit();
  xTaskCreatePinnedToCore(spotifyTask, "spotify", 16384, nullptr, tskIDLE_PRIORITY, nullptr, 0);   // HTTPS needs room; lowest priority
}

void spotifyRefresh() { stopped = false; retryAt = 0; backoff = 30000; pollNow = true; }   // also clears a stop
const char* spotifyIssue() { return issue; }

// ---------------- For the rest of the bot (main loop) ----------------
static SpNow snap() { SpNow s; taskENTER_CRITICAL(&spMux); s = spState; taskEXIT_CRITICAL(&spMux); return s; }

bool spotifyPlaying() {
  if (!cfg.spotify || !spotifyConfigured()) return false;
  SpNow s = snap();
  uint32_t fresh = max((uint32_t)30000, (uint32_t)cfg.sp_poll * 4000UL);
  return s.valid && s.playing && millis() - s.at < fresh;
}

static char tTitle[48], tArtist[32];
const char* spotifyTitle() { SpNow s = snap(); strlcpy(tTitle, s.titleOk ? s.title : "", sizeof(tTitle)); return tTitle; }
const char* spotifyArtist() { SpNow s = snap(); strlcpy(tArtist, s.artist, sizeof(tArtist)); return tArtist; }
uint32_t spotifyTrack() { SpNow s = snap(); return s.id[0] ? hashStr(s.id) : 0; }

void spotifyStatus() {
  if (!spotifyConfigured()) { Serial.println("spotify: off - run tools/spotify_token.py and add SPOTIFY_* to secrets.h"); return; }
  SpNow s = snap();
  if (issue[0]) Serial.printf("spotify: problem: %s\n", issue);
  Serial.printf("spotify: %s, last reply %d, %s%s%s\n", cfg.spotify ? "on" : "off (setting)", lastCode,
                spotifyPlaying() ? "playing: " : (s.valid ? "not playing" : "no reply yet"),
                spotifyPlaying() && s.titleOk ? s.title : "", spotifyPlaying() && !s.titleOk ? "(title not shown)" : "");
}
