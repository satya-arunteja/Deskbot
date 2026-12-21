// wifisetup.cpp - Wi-Fi setup from a phone, no code editing needed.
// The bot opens its own Wi-Fi "Deskbot-Setup" (password shown on screen). Join it,
// a setup page opens (or go to 192.168.4.1), pick your network, type the password.
// Saved networks live in flash (NVS); secrets.h networks still work as a fallback.
#include "deskbot.h"
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>

bool portalActive = false;
static WebServer* server = nullptr;
static DNSServer dns;
static char apPass[9];
static uint32_t portalStart = 0, restartAt = 0;
static String scanOptions;

bool savedWifi(String& ssid, String& pass) {
  Preferences p;
  p.begin("wifi", true);
  ssid = p.getString("ssid", "");
  pass = p.getString("pass", "");
  p.end();
  return ssid.length() > 0;
}

void forgetWifi() {
  Preferences p;
  p.begin("wifi", false);
  p.clear();
  p.end();
  Serial.println("wifi: saved network forgotten (secrets.h networks still apply)");
}

static String htmlEscape(const String& s) {
  String o;
  for (char c : s) {
    if (c == '<') o += "&lt;"; else if (c == '>') o += "&gt;"; else if (c == '&') o += "&amp;";
    else if (c == '"') o += "&quot;"; else o += c;
  }
  return o;
}

static void handleRoot() {
  String page =
    "<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width,initial-scale=1'>"
    "<title>Deskbot setup</title><style>body{font-family:sans-serif;max-width:420px;margin:24px auto;padding:0 16px}"
    "select,input,button{width:100%;padding:10px;margin:6px 0;font-size:16px;box-sizing:border-box}</style></head><body>"
    "<h2>Deskbot Wi-Fi</h2><form method='POST' action='/save'>"
    "<label>Network</label><select name='ssid'>" + scanOptions + "</select>"
    "<label>or type the name</label><input name='ssid2' placeholder='(optional)'>"
    "<label>Password</label><input name='pass' type='password'>"
    "<button type='submit'>Save and restart</button></form>"
    "<p style='color:#666'>2.4 GHz networks only.</p></body></html>";
  server->send(200, "text/html", page);
}

static void handleSave() {
  String ssid = server->arg("ssid2").length() ? server->arg("ssid2") : server->arg("ssid");
  String pass = server->arg("pass");
  if (!ssid.length()) { server->send(400, "text/plain", "No network chosen"); return; }
  Preferences p;
  p.begin("wifi", false);
  p.putString("ssid", ssid);
  p.putString("pass", pass);
  p.end();
  server->send(200, "text/html", "<html><body style='font-family:sans-serif'><h3>Saved. Deskbot is restarting...</h3></body></html>");
  Serial.printf("wifi: saved network '%s', restarting\n", ssid.c_str());
  restartAt = millis() + 1500;
}

static void handleRedirect() {            // phones probe random URLs: send them to the page
  server->sendHeader("Location", "http://192.168.4.1/", true);
  server->send(302, "text/plain", "");
}

void startPortal() {
  if (portalActive) return;
  portalActive = true;
  portalStart = millis();
  snprintf(apPass, sizeof(apPass), "%08lu", (unsigned long)(esp_random() % 100000000UL));

  WiFi.disconnect(true);
  delay(100);
  WiFi.mode(WIFI_AP_STA);
  int n = WiFi.scanNetworks();
  scanOptions = "";
  for (int i = 0; i < n && i < 15; i++) {
    String s = htmlEscape(WiFi.SSID(i));
    if (s.length() && scanOptions.indexOf(">" + s + "<") < 0) scanOptions += "<option>" + s + "</option>";
  }
  WiFi.softAP("Deskbot-Setup", apPass);
  dns.start(53, "*", WiFi.softAPIP());
  server = new WebServer(80);
  server->on("/", HTTP_GET, handleRoot);
  server->on("/save", HTTP_POST, handleSave);
  server->onNotFound(handleRedirect);
  server->begin();
  Serial.println("wifi: setup page open - join 'Deskbot-Setup' (password on screen), then 192.168.4.1");
}

void portalLoop() {
  if (!portalActive) return;
  dns.processNextRequest();
  server->handleClient();
  if (restartAt && millis() > restartAt) ESP.restart();
  if (millis() - portalStart > 10UL * 60 * 1000) {          // give up after 10 minutes
    Serial.println("wifi: setup timed out, restarting");
    delay(100);
    ESP.restart();
  }
}

void drawPortal() {
  u8g2.setFont(u8g2_font_helvB10_tf);
  u8g2.drawStr(2, 12, "Wi-Fi setup");
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(2, 28, "Join: Deskbot-Setup");
  char b[24];
  snprintf(b, sizeof(b), "Pass: %s", apPass);
  u8g2.drawStr(2, 41, b);
  u8g2.drawStr(2, 54, "Open: 192.168.4.1");
  drawWifiIcon(114, 14, (millis() / 300) % 4, 0.8f);
}
