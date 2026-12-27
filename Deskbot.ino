// Deskbot - main loop. The rest lives in the module files (see deskbot.h for the map).
#include "deskbot.h"
#include <SPI.h>

uint32_t fpsValue = 0;
static uint32_t lastFrame = 0, fpsFrames = 0, fpsLast = 0, totalFrames = 0;

void setup();
void loop();

void setup() {
  Serial.begin(115200);
  loadSettings();
  systemBoot();
  brainLoad();
  statsLoad();
  routineBegin();
  catBegin();
  pinMode(PIN_BTN, INPUT_PULLUP);
  randomSeed(esp_random());

  SPI.begin(PIN_CLK, -1, PIN_DIN, -1);   // no MISO, so GPIO 19 stays free for DC
  u8g2.begin();
  u8g2.setContrast(0);

  markStage(ST_WIFI);
  startNetwork();
  if (!safeMode) { startWeather(); startSpotify(); }     // safe mode after repeated crashes: no network jobs

  nextBlink = WAKE_MS + 800;
  goScene(SC_WAKE);
  Serial.printf("deskbot %s ready. Type 'help'.\n", FW_VERSION);
}

void loop() {
  uint32_t now = millis();

  if (portalRequested && !portalActive) { portalRequested = false; mode = MODE_FACE; u8g2.setPowerSave(0); u8g2.setContrast(cfg.bright); asleep = false; startPortal(); }
  portalLoop();

  pollButton();
  readSerial();
  handleNetwork();
  brainTick(now);
  interactTick(now);
  activityTick(now);
  weatherTick(now);
  routineTick(now);                 // learns your day (v1.7.0)
  weatherCardTick(now);             // weather screen: morning + rain coming
  actTick(now);
  phoneTick();

  uint32_t fm = frameMs();
  if (now - lastFrame >= fm) {
    lastFrame = (now - lastFrame > 200) ? now : lastFrame + fm;
    updateFace(now);
    if (!asleep) {
      if (scene == SC_FACE && !portalActive) updateAttention(now);
      render(now);
      fpsFrames++;
    }
    totalFrames++;
    systemTick(now, totalFrames);
  }
  if (now - fpsLast >= 1000) { fpsValue = fpsFrames; fpsFrames = 0; fpsLast = now; }
  noteLoopTime(millis() - now);
}
