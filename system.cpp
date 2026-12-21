// system.cpp - firmware health: version, status report, OTA self-test + rollback
#include "deskbot.h"
#include <WiFi.h>
#include "esp_ota_ops.h"
#include "esp_system.h"

// The ESP32 core would normally accept a new OTA firmware immediately at boot.
// Returning true here tells it: "wait, I will confirm it myself after a self-test".
// If the new firmware crashes or reboots before confirming, the bootloader
// automatically goes back to the previous working firmware.
extern "C" bool verifyRollbackLater() { return true; }

static bool pendingVerify = false;
static uint32_t loopMaxMs = 0, loopMaxShown = 0, nextHeapCheck = 0;

// longest main-loop pass, to spot anything that blocks (shown in 'status')
void noteLoopTime(uint32_t ms) { if (ms > loopMaxMs) loopMaxMs = ms; }
static uint32_t frameCountAtBoot = 0;

static const char* resetReasonText(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_POWERON:   return "power-on";
    case ESP_RST_SW:        return "software restart";
    case ESP_RST_PANIC:     return "crash (panic)";
    case ESP_RST_INT_WDT:   return "watchdog (interrupt)";
    case ESP_RST_TASK_WDT:  return "watchdog (task)";
    case ESP_RST_WDT:       return "watchdog";
    case ESP_RST_BROWNOUT:  return "brownout (power dip)";
    case ESP_RST_DEEPSLEEP: return "wake from deep sleep";
    case ESP_RST_EXT:       return "reset pin";
    default:                return "other";
  }
}

void systemBoot() {
  const esp_partition_t* running = esp_ota_get_running_partition();
  esp_ota_img_states_t st;
  if (running && esp_ota_get_state_partition(running, &st) == ESP_OK && st == ESP_OTA_IMG_PENDING_VERIFY) {
    pendingVerify = true;
    Serial.println("ota: new firmware - self-test running (30 s)");
  }
  const esp_partition_t* bad = esp_ota_get_last_invalid_partition();
  if (bad) Serial.printf("ota: an earlier update in %s failed and was rolled back\n", bad->label);
  Serial.printf("boot: deskbot %s, reset reason: %s\n", FW_VERSION, resetReasonText(esp_reset_reason()));
}

// Called every frame. Confirms a new OTA firmware once it has proven itself.
void systemTick(uint32_t now, uint32_t frames) {
  if (now >= nextHeapCheck) {                          // memory watch: warn early, once a minute
    nextHeapCheck = now + 60000;
    if (ESP.getFreeHeap() < 30000) Serial.printf("warning: low memory, %u B free\n", ESP.getFreeHeap());
    loopMaxShown = loopMaxMs; loopMaxMs = 0;
  }
  if (!pendingVerify) return;
#if SIMULATE_BAD_UPDATE
  if (now > 10000) { Serial.println("ota: SIMULATED bad firmware - restarting without confirming"); delay(100); esp_restart(); }
  return;
#endif
  if (frameCountAtBoot == 0) frameCountAtBoot = frames;
  bool ranLongEnough = now > 30000;
  bool loopAlive     = (frames - frameCountAtBoot) > 300;      // the face kept rendering
  bool memoryOk      = ESP.getFreeHeap() > 20000;
  if (ranLongEnough && loopAlive && memoryOk) {
    esp_ota_mark_app_valid_cancel_rollback();
    pendingVerify = false;
    Serial.println("ota: self-test passed - new firmware confirmed");
  }
}

void printStatus() {
  uint32_t s = millis() / 1000;
  Serial.printf("version:   %s\n", FW_VERSION);
  Serial.printf("uptime:    %lud %02luh %02lum %02lus\n", (unsigned long)(s / 86400), (unsigned long)(s / 3600 % 24),
                (unsigned long)(s / 60 % 60), (unsigned long)(s % 60));
  Serial.printf("memory:    free %u B, lowest %u B, largest block %u B\n",
                ESP.getFreeHeap(), ESP.getMinFreeHeap(), ESP.getMaxAllocHeap());
  Serial.printf("reset:     %s\n", resetReasonText(esp_reset_reason()));
  const esp_partition_t* running = esp_ota_get_running_partition();
  Serial.printf("firmware:  slot %s%s\n", running ? running->label : "?", pendingVerify ? " (self-test pending)" : "");
  if (WiFi.status() == WL_CONNECTED)
    Serial.printf("wifi:      %s, %d dBm\n", WiFi.SSID().c_str(), WiFi.RSSI());
  else
    Serial.println("wifi:      not connected");
  Serial.printf("time:      %s\n", timeValid() ? "synced" : "not synced");
  Serial.printf("fps:       %lu   slowest loop (last min): %lu ms\n", (unsigned long)fpsValue,
                (unsigned long)max(loopMaxShown, loopMaxMs));
  Serial.printf("attention: %s\n", ATTN_NAMES[attention]);
}
