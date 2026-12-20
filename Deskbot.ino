// Deskbot - main loop. The rest lives in the module files (see deskbot.h for the map).
#include "deskbot.h"
#include <SPI.h>

uint32_t fpsValue = 0;
static uint32_t lastFrame = 0, fpsFrames = 0, fpsLast = 0;

void setup();
void loop();

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BTN, INPUT_PULLUP);
  randomSeed(esp_random());

  SPI.begin(PIN_CLK, -1, PIN_DIN, -1);   // no MISO, so GPIO 19 stays free for DC
  u8g2.begin();
  u8g2.setContrast(0);

  startNetwork();

  nextBlink = WAKE_MS + 800;
  goScene(SC_WAKE);
  Serial.printf("deskbot %s ready. Type 'help'.\n", FW_VERSION);
}

void loop() {
  uint32_t now = millis();

  pollButton();
  readSerial();
  handleNetwork();

  if (now - lastFrame >= FRAME_MS) {
    lastFrame = (now - lastFrame > 200) ? now : lastFrame + FRAME_MS;
    updateFace(now);
    if (!asleep) {
      if (scene == SC_FACE) updateAttention(now);
      render(now);
      fpsFrames++;
    }
  }
  if (now - fpsLast >= 1000) { fpsValue = fpsFrames; fpsFrames = 0; fpsLast = now; }
}
