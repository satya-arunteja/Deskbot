// net.cpp - Wi-Fi (background task on core 0), OTA updates, internet time
#include "deskbot.h"
#include <WiFi.h>
#include <WiFiMulti.h>
#include <ArduinoOTA.h>

volatile bool wifiUp = false;
volatile bool portalRequested = false;
static WiFiMulti wifiMulti;
static bool otaReady = false, wifiWasUp = false;

static void wifiTask(void*) {
  WiFi.setHostname(HOSTNAME);
  WiFi.mode(WIFI_STA);
  int networks = 0;
  static String savedSsid, savedPass;                 // network saved from the phone setup page
  if (savedWifi(savedSsid, savedPass)) { wifiMulti.addAP(savedSsid.c_str(), savedPass.c_str()); networks++; }
  if (strlen(WIFI1_SSID) > 0) { wifiMulti.addAP(WIFI1_SSID, WIFI1_PASS); networks++; }
  if (strlen(WIFI2_SSID) > 0) { wifiMulti.addAP(WIFI2_SSID, WIFI2_PASS); networks++; }
  if (networks == 0) { Serial.println("wifi: no network known - opening setup page"); portalRequested = true; }
  for (;;) {
    if (!portalActive && networks > 0 && WiFi.status() != WL_CONNECTED) wifiMulti.run(8000);
    wifiUp = !portalActive && (WiFi.status() == WL_CONNECTED);
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}

void startNetwork() {
  xTaskCreatePinnedToCore(wifiTask, "wifi", 4096, nullptr, 1, nullptr, 0);
}

static void setupOTA() {
  ArduinoOTA.setHostname(HOSTNAME);
  ArduinoOTA.setPassword(OTA_PASSWORD);
  ArduinoOTA.onStart([]() { brainSave(); Serial.println("ota: start"); drawMessage("Updating...", 0); });
  ArduinoOTA.onProgress([](unsigned int p, unsigned int t) { drawMessage("Updating...", p * 100 / t); });
  ArduinoOTA.onEnd([]() {
    Serial.println("ota: done, restarting");
    drawMessage("Done! Restarting", 100);
    for (int c = 255; c >= 0; c -= 15) { u8g2.setContrast(c); delay(20); }
  });
  ArduinoOTA.onError([](ota_error_t e) { Serial.printf("ota: error %u\n", e); });
  ArduinoOTA.begin();
  Serial.printf("ota: ready as %s.local\n", HOSTNAME);
}

void handleNetwork() {
  if (wifiUp != wifiWasUp) {
    if (wifiUp) markStage(ST_RUN);
    if (wifiUp) Serial.printf("wifi: connected to %s, IP %s\n", WiFi.SSID().c_str(),
                              WiFi.localIP().toString().c_str());
    else        Serial.println("wifi: lost connection, retrying");
    if (scene == SC_FACE) { toastOk = wifiUp; toastUntil = millis() + TOAST_MS; }
    wifiWasUp = wifiUp;
  }
  if (wifiUp && !otaReady) {
    setupOTA();
    configTzTime(TZ_INFO, "pool.ntp.org", "time.google.com");
    otaReady = true;
  }
  if (otaReady) ArduinoOTA.handle();

  static bool timeWasValid = false;
  if (!timeWasValid && timeValid()) {
    timeWasValid = true;
    struct tm ti;
    nowTm(ti);
    char b[32];
    strftime(b, sizeof(b), "%a %d %b %Y %H:%M:%S", &ti);
    Serial.printf("time: synced, %s\n", b);
  }
}
