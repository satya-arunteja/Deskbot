// deskbot.h - one map of the whole firmware: settings, types, shared state, functions.
// Every .cpp file includes this header.
#pragma once
#include <Arduino.h>
#include <U8g2lib.h>
#include <time.h>
#include "secrets.h"

#define FW_VERSION "0.3.0"

// Set to 1 only to test OTA rollback: the firmware restarts before confirming itself.
#define SIMULATE_BAD_UPDATE 0

// ---------------- Hardware ----------------
#define PIN_CLK 18
#define PIN_DIN 23
#define PIN_CS   5
#define PIN_DC  19
#define PIN_RST 21
#define PIN_BTN  0   // BOOT button on the board

extern U8G2_SSD1309_128X64_NONAME0_F_4W_HW_SPI u8g2;

// ---------------- Fixed settings ----------------
constexpr const char* TZ_INFO     = "IST-5:30";
constexpr uint32_t PEEK_MS        = 5000;
constexpr uint32_t SHOW_CLOCK_MS  = 6000;
constexpr uint32_t CHIME_MS       = 8000;

// ---------------- Tunable settings (settings.cpp, editable over Serial) ----------------
struct Config {
  int32_t idle_s, clock_s, peek_s, clock_24h, chime;
  int32_t night_on, night_off, quiet_on, quiet_off;
  int32_t bright, bright_idle, bright_clock, bright_night;
  int32_t hi_intro, fps;
};
extern Config cfg;
inline uint32_t frameMs() { return 1000UL / (uint32_t)cfg.fps; }

// ---------------- Timing (ms) ----------------
constexpr uint32_t BLINK_MS        = 160;
constexpr uint32_t WAKE_MS         = 1300;
constexpr uint32_t WIFI_TIMEOUT_MS = 10000;
constexpr uint32_t WIFI_OK_MS      = 1800;
constexpr uint32_t WIFI_FAIL_MS    = 1400;
constexpr uint32_t HI_MS           = 3000;
constexpr uint32_t TOAST_MS        = 1800;

constexpr float EYE_LX = 40, EYE_RX = 88, EYE_Y = 32;

// ---------------- Types ----------------
enum Mood : uint8_t { NEUTRAL, HAPPY, SAD, SLEEPY, ANGRY, BORED, MOOD_COUNT };
enum Scene : uint8_t { SC_WAKE, SC_WIFI_SEARCH, SC_WIFI_OK, SC_WIFI_FAIL, SC_HI, SC_FACE };
enum Attn : uint8_t { AT_ACTIVE, AT_IDLE, AT_CLOCK, AT_NIGHT };
enum : uint8_t { EV_TAP, EV_DTAP, EV_LONG };

struct EyeShape {
  float w, h, r;     // eye size and corner radius
  float dx, dy;      // offset: where the eyes sit / look
  float lidTop;      // flat top lid
  float lidAngry;    // slanted lid, deeper at the inner corner
  float lidSad;      // slanted lid, deeper at the outer corner
  float happyCut;    // curved cut from below (smiling eyes)
};

extern const char* const MOOD_NAMES[MOOD_COUNT];
extern const char* const SCENE_NAMES[];
extern const char* const ATTN_NAMES[];
extern const EyeShape MOOD_SHAPES[MOOD_COUNT];

// ---------------- Shared state ----------------
// face.cpp
extern Mood mood, reactionMood, fxMood;
extern uint32_t reactionUntil;
extern EyeShape cur;
extern float openK, pop, popVel;
extern uint8_t lastKey;
extern int shakeX;
extern float glanceX, glanceY, glanceTX, glanceTY;
extern uint32_t nextGlance, nextBlink, blinkStart;
extern bool blinking;
// scenes.cpp
extern Scene scene;
extern uint32_t sceneStart;
extern bool fullIntro, sceneGlance;
extern uint32_t toastUntil;
extern bool toastOk;
// clockface.cpp
extern uint32_t lastInteraction;
extern Attn attention;
extern float clockK;
extern uint32_t clockShowUntil, chimeUntil, nextPeek;
extern float contrastNow;
extern uint8_t contrastSent;
extern bool forceNight;
// input.cpp
extern bool asleep;
// net.cpp
extern volatile bool wifiUp;
// Deskbot.ino
extern uint32_t fpsValue;

// ---------------- Functions ----------------
// gfx.cpp - math + drawing primitives
float clamp01(float x);
float lerpf(float a, float b, float t);
float approach(float c, float t, float k);
float easeOut(float t);
float easeOutBack(float t);
void drawArc(float cx, float cy, float r, float a0, float a1);
void drawSparkle(int x, int y, int s);
void drawBlush(int cx, int cy);
void drawTear(int x, int y);
void drawZ(int x, int y, int s);
void drawVein(float cx, float cy, float k);
void drawCheck(int x, int y);
void drawWifiIcon(float cx, float cy, int level, float k);
void drawPaw(float px, float py, float ang);
void drawHiBubble(int x, int y);
void drawMessage(const char* msg, int pct);

// face.cpp - eyes and mood effects
float blinkScale(uint32_t now);
void drawEye(float cx, float cy, const EyeShape& s, float scale, bool leftEye);
void drawEyes(float scale);
void drawMoodFx(Mood m, uint32_t now, float lx, float rx, float ey, float hw, float hh);
void updateFace(uint32_t now);

// scenes.cpp - intro scenes and rendering
void goScene(Scene s);
EyeShape sceneTarget(uint32_t now);
void render(uint32_t now);

// clockface.cpp - time, clock face, attention + dimming
bool timeValid();
bool nowTm(struct tm& ti);
bool isNight();
int displayHour(const struct tm& ti);
void drawClock(int yOff, uint32_t now);
void drawMiniTime();
void updateAttention(uint32_t now);

// input.cpp - button, Serial commands, sleep
void handleEvent(uint8_t e);
void pollButton();
void readSerial();
void goToSleep();
void wakeUp();

// net.cpp - Wi-Fi, OTA, internet time
void startNetwork();
void handleNetwork();

// settings.cpp - tunable values
void loadSettings();
bool setSetting(const char* key, int32_t value);
bool getSetting(const char* key, int32_t& out);
void resetSettings();
void printSettings();
bool inHourWindow(int h, int on, int off);

// system.cpp - version, status, OTA self-test + rollback
void systemBoot();
void systemTick(uint32_t now, uint32_t frames);
void printStatus();
