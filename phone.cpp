// phone.cpp - the bot's own web server on your Wi-Fi.
// Open the page from the QR code (menu > Phone). Phone and bot must be on the same Wi-Fi.
//   GET  /            the page (phonepage.h)
//   GET  /api/state   mood, needs, game, weather...      (all /api/ calls need ?k=PIN when phone_pin = 1)
//   GET  /api/info    expressions, moods, settings
//   POST /api/cmd     c=<any Serial command>            e.g. "expr love", "act music", "set bright 120"
//   POST /api/msg     t=<text, max 80>, s=<seconds, 0 = until tap>
//   POST /api/game    c=1|0 (take control), d=0..3 (right, down, left, up), p=0..127 (paddle)
//   GET  /api/screen  the bot's screen right now: 1024 bytes, U8g2 page layout (8 pages x 128 columns)
//   GET  /manifest.json, /icon.png   for "Add to Home screen"
// The page is also at http://deskbot.local (the name OTA already announces on your Wi-Fi).
#include "deskbot.h"
#include "secrets.h"
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include "phonepage.h"
#include "icon.h"

static WebServer web(80);
static bool webOn = false, mdnsHttp = false;
static uint32_t nextMdnsTry = 0;
static char jbuf[6144];

static bool authed() {
  if (!cfg.phone_pin) return true;
  if (web.arg("k").toInt() == phonePin()) return true;
  web.send(401, "application/json", "{\"err\":\"pin\"}");
  return false;
}

static void sendJson(void (*fill)(JBuf&)) {
  JBuf j(jbuf, sizeof(jbuf));
  fill(j);
  web.sendHeader("Cache-Control", "no-store");
  web.send(200, "application/json", jbuf);
}

static void ok() { web.send(200, "application/json", "{\"ok\":true}"); }

static void routes() {
  web.on("/", HTTP_GET, [] {
    web.sendHeader("Cache-Control", "no-cache");
    web.send_P(200, "text/html", PHONE_PAGE);
  });
  web.on("/api/state", HTTP_GET, [] { if (authed()) sendJson(stateJson); });
  web.on("/api/info",  HTTP_GET, [] { if (authed()) sendJson(infoJson); });
  web.on("/api/cmd", HTTP_POST, [] {
    if (!authed()) return;
    char c[64];
    strlcpy(c, web.arg("c").c_str(), sizeof(c));
    if (!c[0]) { web.send(400, "application/json", "{\"err\":\"empty\"}"); return; }
    Serial.printf("phone> %s\n", c);
    runCommand(c);
    ok();
  });
  web.on("/api/msg", HTTP_POST, [] {
    if (!authed()) return;
    showMessage(web.arg("t").c_str(), web.hasArg("s") ? web.arg("s").toInt() : 10);
    ok();
  });
  web.on("/api/game", HTTP_POST, [] {
    if (!authed()) return;
    if (web.hasArg("c")) setGameManual(web.arg("c").toInt() == 1);
    gameControl(web.hasArg("d") ? web.arg("d").toInt() : -1, web.hasArg("p") ? web.arg("p").toInt() : -1);
    ok();
  });
  web.on("/api/screen", HTTP_GET, [] {
    if (!authed()) return;
    web.sendHeader("Cache-Control", "no-store");
    web.sendHeader("X-Dark", asleep ? "1" : "0");
    web.setContentLength(1024);
    web.send(200, "application/octet-stream", "");
    web.sendContent((const char*)u8g2.getBufferPtr(), 1024);   // the last frame drawn (same task as render)
  });
  web.on("/manifest.json", HTTP_GET, [] {
    char m[320];
    snprintf(m, sizeof(m),
             "{\"name\":\"%s\",\"short_name\":\"%s\",\"start_url\":\"/\",\"display\":\"standalone\","
             "\"background_color\":\"#0c0d11\",\"theme_color\":\"#0c0d11\","
             "\"icons\":[{\"src\":\"/icon.png\",\"sizes\":\"192x192\",\"type\":\"image/png\"}]}",
             botName(), botName());
    web.send(200, "application/manifest+json", m);
  });
  web.on("/icon.png", HTTP_GET, [] {
    web.sendHeader("Cache-Control", "max-age=86400");
    web.send_P(200, "image/png", (const char*)ICON_PNG, ICON_PNG_LEN);
  });
  web.onNotFound([] { web.send(404, "text/plain", "not found"); });
}

void phoneTick() {
  if (safeMode) return;
  bool want = WiFi.status() == WL_CONNECTED && !portalActive;
  if (want && !webOn) {
    static bool routed = false;
    if (!routed) { routes(); routed = true; }
    markStage(ST_PHONE);
    web.begin();
    markStage(ST_RUN);
    webOn = true;
    Serial.printf("phone: page at http://%s/  (PIN %s)\n", WiFi.localIP().toString().c_str(),
                  cfg.phone_pin ? String(phonePin()).c_str() : "off");
  } else if (!want && webOn) {
    web.stop();
    webOn = false;
    mdnsHttp = false;
  }
  // announce the page as http://deskbot.local once OTA has started mDNS (it owns the name)
  if (webOn && !mdnsHttp && millis() >= nextMdnsTry) {
    nextMdnsTry = millis() + 5000;
    if (MDNS.addService("http", "tcp", 80)) { mdnsHttp = true; Serial.printf("phone: also at http://%s.local/\n", HOSTNAME); }
  }
  if (webOn) web.handleClient();
}
