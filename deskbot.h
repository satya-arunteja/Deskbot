// deskbot.h - one map of the whole firmware: settings, types, shared state, functions.
// Every .cpp file includes this header.
#pragma once
#include <Arduino.h>
#include <U8g2lib.h>
#include <time.h>
#include "secrets.h"
#ifndef WEATHER_LAT          // older secrets.h without a location: weather stays off
#define WEATHER_LAT ""
#endif
#ifndef WEATHER_LON
#define WEATHER_LON ""
#endif
#ifndef SPOTIFY_CLIENT_ID     // Spotify is optional: without these the bot simply doesn't watch your music
#define SPOTIFY_CLIENT_ID ""
#endif
#ifndef SPOTIFY_CLIENT_SECRET
#define SPOTIFY_CLIENT_SECRET ""
#endif
#ifndef SPOTIFY_REFRESH_TOKEN
#define SPOTIFY_REFRESH_TOKEN ""
#endif

#define FW_VERSION "1.8.1"
#define BOT_NAME   "deskbot_satya!"           // default name; change it any time from the phone or with: name <text>

#define COUNT_OF(a) (sizeof(a) / sizeof((a)[0]))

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
  int32_t greet, welcome_h, seek_cap;
  int32_t focus_min, break_min, self_play, weather, weather_min;
  int32_t acts, music_s, music_ph, busy_ph, busy_on, busy_off;
  int32_t phone_pin;
  int32_t bed_time, bed_dark, nap_on, nap_off, nap_min;
  int32_t curiosity, spotify, sp_poll, sp_title;
  int32_t sky, sky_ph;
  int32_t work_side, work_focus;
  int32_t learn, bed_auto, learn_doze, wk_sat;
  int32_t cat, cat_pd;
  int32_t wx_tell;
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
enum : uint8_t { EV_TAP, EV_DTAP, EV_TTAP, EV_POKES, EV_LONG, EV_HOLD };
enum Greeting : uint8_t { GREET_NONE, GREET_MORNING, GREET_WELCOME, GREET_SLEEPY };
enum Mode : uint8_t { MODE_FACE, MODE_MENU, MODE_FOCUS, MODE_TIMER, MODE_SNAKE, MODE_BRICKS, MODE_STATS, MODE_PHONE };
enum WeatherKind : uint8_t { W_CLEAR, W_CLOUDY, W_FOG, W_RAIN, W_STORM, W_SNOW, W_HOT };
#define WX_HOURS 12
struct Weather {
  bool valid;
  float tempC;
  uint8_t cat;            // WeatherKind
  bool isDay;
  int16_t sunriseMin, sunsetMin;   // minutes after midnight
  uint32_t fetchedAt;
  // added in v1.8.1 (all from the same free Open-Meteo request)
  float feelsC = 0, hiC = 0, loC = 0;
  uint8_t humidity = 0, rainMax = 0;         // %, today's highest chance of rain
  uint8_t hours = 0, firstHour = 0;          // hourly forecast from the current hour
  int8_t hT[WX_HOURS] = {};                  // temperature
  uint8_t hP[WX_HOURS] = {}, hC[WX_HOURS] = {};   // rain chance %, kind
};

struct EyeShape {
  float w, h, r;     // eye size and corner radius
  float dx, dy;      // offset: where the eyes sit / look
  float lidTop;      // flat top lid
  float lidAngry;    // slanted lid, deeper at the inner corner
  float lidSad;      // slanted lid, deeper at the outer corner
  float happyCut;    // curved cut from below (smiling eyes)
  float lidBot;      // flat bottom lid
  float asym;        // -0.5..0.5: one eye bigger than the other
};

// How an eye is drawn
enum EyeStyle : uint8_t { ST_ROUND, ST_ARC_HAPPY, ST_ARC_SLEEP, ST_LINE, ST_SQUEEZE, ST_HEART,
                          ST_STAR, ST_X, ST_SPIRAL, ST_RING, ST_DOT, ST_WINK };
// Effects drawn around the eyes (bit flags, combine with |)
enum : uint16_t {
  FX_BLUSH = 1 << 0, FX_SPARKLE = 1 << 1, FX_TEARS = 1 << 2, FX_STREAM = 1 << 3,
  FX_ZZZ = 1 << 4, FX_VEIN = 1 << 5, FX_DOTS = 1 << 6, FX_PUFF = 1 << 7,
  FX_SWEAT = 1 << 8, FX_QUESTION = 1 << 9, FX_EXCLAIM = 1 << 10, FX_GLOOM = 1 << 11,
  FX_NOTE = 1 << 12, FX_STEAM = 1 << 13, FX_HEARTS = 1 << 14, FX_BUBBLE = 1 << 15
};
// Motion layered on top of an expression
enum AnimStyle : uint8_t { AN_NONE, AN_SHAKE, AN_BOUNCE, AN_WIGGLE, AN_PULSE, AN_DART, AN_FLOAT, AN_TREMBLE };

enum ExprId : uint8_t {
  E_NEUTRAL, E_CALM, E_CURIOUS, E_SKEPTICAL, E_FOCUSED, E_THINKING,
  E_HAPPY, E_JOY, E_LAUGH, E_LOVE, E_EXCITED, E_PROUD, E_GIGGLE, E_WINK, E_GRATEFUL,
  E_SAD, E_CRYING, E_LONELY, E_POUT, E_HURT,
  E_SLEEPY, E_DROWSY, E_YAWN, E_DOZING, E_SLEEPING,
  E_ANGRY, E_ANNOYED, E_FURIOUS, E_GRUMPY,
  E_BORED, E_UNIMPRESSED, E_SIGH, E_RESTLESS,
  E_SURPRISED, E_SHOCKED, E_SCARED, E_CONFUSED, E_DIZZY, E_EMBARRASSED, E_MISCHIEVOUS,
  E_COUNT
};

struct Expression {
  const char* name;
  Mood      family;      // mood it belongs to
  EyeShape  shape;
  EyeStyle  style;
  uint16_t  fx;          // always-on effects
  uint16_t  fxOpt;       // effects each variant may add (50% chance each)
  AnimStyle anim;
  bool      big;         // anticipation: squash before the change
  uint8_t   unlockDay;   // day of friendship it becomes available (0 = always)
};

extern const char* const MOOD_NAMES[MOOD_COUNT];
extern const char* const SCENE_NAMES[];
extern const char* const ATTN_NAMES[];
extern const Expression EXPRS[E_COUNT];
extern const ExprId MOOD_BASE[MOOD_COUNT];

// ---------------- Shared state ----------------
// face.cpp
extern Mood mood;
extern ExprId shownExpr;
extern uint16_t shownFx;
extern uint32_t reactionUntil;
extern uint16_t daysTogether;
extern EyeShape cur;
extern float openK, pop, popVel;
extern uint8_t lastKey;
extern int shakeX;
extern float glanceX, glanceY, glanceTX, glanceTY;
extern uint32_t nextGlance, nextBlink, blinkStart;
extern bool blinking;
// activities.cpp / weather.cpp
extern Mode mode;
extern const char* const MODE_NAMES[];
extern Weather weather;
// brain.cpp
extern float energy, social, fun, affection, annoyance;
extern uint32_t seekUntil;
extern ExprId seekExpr;
// scenes.cpp
extern const char* hiText;
extern bool hiPending;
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
// acts.cpp
extern float faceOffX, faceOffY;
extern float faceScale, faceLiftY;            // whole-face scale (acts) and lift (mouth moments)
extern float eyeOpenTL, eyeOpenTR;            // per-eye open target, 1 = open, ~0.1 = closed (one-eye peek)
void oneEyePeek(uint32_t ms);
// net.cpp / wifisetup.cpp
extern volatile bool wifiUp;
extern volatile bool portalRequested;
extern bool portalActive;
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
void drawHiBubble(int x, int y, const char* text);
void drawMessage(const char* msg, int pct);

// face.cpp - expression engine, effects, idle life
float blinkScale(uint32_t now);
void drawEyes(float scale, uint32_t now);
void drawFx(uint16_t fx, uint32_t now);
void updateFace(uint32_t now);
EyeShape faceTarget(uint32_t now);
void playReaction(ExprId e, uint32_t ms);
ExprId pickExpr(const ExprId* list, uint8_t n);
bool exprUnlocked(ExprId e);
int findExpr(const char* name);
void listExprs();
void startSlideshow();
void stopSlideshow();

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
void handleEvent(uint8_t e, uint8_t clicks = 1);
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

// brain.cpp - needs, mood, memory, greetings, quiet hours
void brainLoad();
void brainSave();
void brainReset();
void brainTick(uint32_t now);
Greeting brainOnInteraction(uint32_t now);
void brainNoteShown(ExprId e);
void brainManualMood();
void brainOnGame(bool won);
void brainOnPoke(uint8_t streak);
void brainUnlockAll();
uint8_t likeWeight(ExprId e);
bool inQuiet();
bool morningStarted(const struct tm& ti);
void printBrain();

// interact.cpp - gesture meanings, poke escalation, petting, easter eggs
void onTap(uint32_t now, uint8_t clicks);
void onDoubleTap(uint32_t now);
void onTripleTap(uint32_t now);
void interactTick(uint32_t now);

// activities.cpp - menu, focus, timer, stats, running games
void statsLoad();
void enterMode(Mode m);
void startTimer(uint16_t minutes);
bool activityEvent(uint8_t e, uint8_t clicks = 1);
void activityTick(uint32_t now);
uint8_t activityBrightness();
void renderMode(uint32_t now);

// games.cpp - self-playing Snake and Brick Breaker
void snakeStart();
int snakeTick(uint32_t now, int* score);
void snakeDraw(uint32_t now);
void bricksStart();
int bricksTick(uint32_t now, int* score, int* event);
void bricksDraw(uint32_t now);

// weather.cpp - Open-Meteo weather + sunrise/sunset
void startWeather();
void weatherRefresh();
void weatherTick(uint32_t now);
bool weatherConfigured();
const char* weatherName(uint8_t c);
bool isEvening();
int sunriseMinutes();
void drawWeatherIcon(int x, int y, uint8_t kind);
void drawWeatherFx(uint32_t now);

// wifisetup.cpp - phone setup page for Wi-Fi
void startPortal();
void portalLoop();
void drawPortal();
bool savedWifi(String& ssid, String& pass);
void forgetWifi();

// Small JSON writer (fixed buffer, no heap)
struct JBuf {
  char* b; size_t cap, n;
  JBuf(char* buf, size_t c) : b(buf), cap(c), n(0) { b[0] = 0; }
  void raw(const char* s) { while (*s && n + 1 < cap) b[n++] = *s++; b[n] = 0; }
  void num(long v) { char t[16]; snprintf(t, sizeof(t), "%ld", v); raw(t); }
  void str(const char* s) {                       // quoted + escaped
    raw("\"");
    for (; *s && n + 2 < cap; s++) {
      if (*s == '"' || *s == '\\') { b[n++] = '\\'; b[n++] = *s; }
      else if ((uint8_t)*s >= 32) b[n++] = *s;
    }
    b[n] = 0; raw("\"");
  }
  void key(const char* k) { if (n && b[n - 1] != '{' && b[n - 1] != '[') raw(","); str(k); raw(":"); }
  void kv(const char* k, long v) { key(k); num(v); }
  void kv(const char* k, const char* v) { key(k); str(v); }
  void kb(const char* k, bool v) { key(k); raw(v ? "true" : "false"); }
  void sep() { if (n && b[n - 1] != '{' && b[n - 1] != '[') raw(","); }
};

// phoneui.cpp - message screen, QR screen, JSON for the phone page
void showMessage(const char* text, int secs);
bool messageShowing(uint32_t now);
bool messageDismiss();
void drawMessageScreen(uint32_t now);
void drawPhoneScreen(uint32_t now);
void phoneScreenOpen();
uint16_t phonePin();
const char* botName();
bool setBotName(const char* n);
void phoneNewPin();
const char* phoneUrl();
void stateJson(JBuf& j);
void infoJson(JBuf& j);
// phone.cpp - web server on the home Wi-Fi
void phoneTick();
// input.cpp
void runCommand(char* cmd);
// settings.cpp
void settingsJson(JBuf& j);
// games / activities (phone control)
extern bool gameManual;
void gameControl(int dir, int pad);
void setGameManual(bool on);
void gameJson(JBuf& j);
int snakeScoreNow();
int bricksScoreNow();
const char* actName();

// shared clipped drawing (acts.cpp): safe with off-screen coordinates
void clipSpan(int x0, int x1, int y);
void clipPx(int x, int y);
void clipLine(int x0, int y0, int x1, int y1);
void fillRRect(int x, int y, int w, int h, int r);
void fillDisc(int cx, int cy, int r);
void drawMitten(int cx, int cy, int thumbSide);
void drawMittenSz(int cx, int cy, int thumbSide, int w, int h);

// bed.cpp - going to bed: naps, bedtime, the Sleep button
enum BedKind : uint8_t { BED_NAP, BED_NIGHT, BED_NOW };
bool bedRunning();
void bedStart(BedKind k);
bool bedFace(uint32_t now, ExprId& want, uint16_t& fx);
void bedDraw(uint32_t now);
void bedTick(uint32_t now);
void bedTouch(uint32_t now, Greeting g);       // a touch while in bed: wake up gently
void bedWakeNow();
uint8_t bedBrightness();
const char* bedName();

// mouth.cpp - short mouth + hand moments for some expressions
void mouthOnExpr(ExprId e, uint32_t now);
void mouthTick(uint32_t now);
void mouthDraw(uint32_t now);

// system.cpp - crash guard: remembers where a crash happened; 3 crashes in a row -> safe mode
enum Stage : uint8_t { ST_START, ST_WIFI, ST_PHONE, ST_WEATHER, ST_SP_SIGNIN, ST_SP_CHECK, ST_RUN };
void markStage(Stage s);
extern bool safeMode;
// spotify.cpp - your Spotify playing -> headset on
bool spotifyConfigured();
void startSpotify();
void spotifyRefresh();
bool spotifyPlaying();
const char* spotifyTitle();
const char* spotifyArtist();
uint32_t spotifyTrack();
void spotifyStatus();
const char* spotifyIssue();
// weather.cpp - one HTTPS job at a time (weather, Spotify) to keep memory low
void httpsInit();
// Safe HTTPS settings (watchdog fix, v1.4.3): plain HTTP/1.0 replies (no chunked reading, whose wait loop
// never pauses) and at most 3 s per wait - the task watchdog allows 5 s without a pause.
#define HTTPS_SAFE(http) do { (http).useHTTP10(true); (http).setTimeout(3000); (http).setConnectTimeout(5000); } while (0)
bool httpsTake(uint32_t ms);
void httpsGive();

// acts.cpp - animated stories on the face (music act)
bool actRunning();
void actStartMusic(uint32_t now);
// sky.cpp - the sky act (looks up at the weather)
bool skyRunning();
void skyStart(const char* what, uint32_t now);   // "" = from the weather, or clear/cloudy/rain/storm/fog/hot/night
void skyStop();
void skyInterrupt(uint32_t now);
bool skyFace(uint32_t now, ExprId& want, uint16_t& fx);
void skyDraw(uint32_t now);
bool skyTick(uint32_t now);
uint32_t skyLastEnd();
const char* skyName();
int skyProgress();                                 // 0-100
int actProgress();                                 // 0-100, or -1 when it has no end (bed, your Spotify)
// you.cpp - your mood, set from the phone
enum UserMood : uint8_t { UM_NONE, UM_BUSY, UM_TIRED, UM_HAPPY, UM_LOW };
uint8_t userMood();
const char* userMoodName();
long userMoodMinutesLeft();
bool setUserMood(const char* m);
float userActFactor();
uint8_t userIdleWeight(ExprId e, uint8_t w);
float userIdleGap();
bool userNoSeek();
// moodacts.cpp - scenes for your mood: work (busy, Focus option) and coffee (tired)
bool moodActRunning();
const char* moodActName();
const char* moodActKind();
void moodActStart(const char* what, uint32_t now);  // "work", "work front", "work side", "coffee"
void moodActStop();
void moodActInterrupt(uint32_t now);
bool moodActFace(uint32_t now, ExprId& want, uint16_t& fx);
void moodActDraw(uint32_t now);
bool moodActTick(uint32_t now);
int moodActProgress();
void moodActFocus(bool on);
bool moodActFocusView();
void moodActCelebrate();
uint32_t focusLeftMs();
// routine.cpp - learns your day (offline, on the bot only)
void routineBegin();
void routineTick(uint32_t now);
void routineReset();
void routinePrint();
void routineJson(JBuf& j);
int routineBedtimeHM();                             // learned bedtime HHMM, or -1
int bedTimeHM();                                    // what the bed act uses (learned or set)
bool routineOnTime(uint32_t now);
bool routineDozing();
// cat.cpp - Chinnu, the bot's cat (visits)
void catBegin();
bool catRunning();
void catStart(const char* what, uint32_t now);    // "" = random, or sit/nap/play/jump/snub
void catStop();
void catInterrupt(uint32_t now);
bool catFace(uint32_t now, ExprId& want, uint16_t& fx);
void catDraw(uint32_t now);
bool catTick(uint32_t now);
int catProgress();
const char* catName();
const char* catVisitName();
void setCatName(const char* n);
// wxcard.cpp - the weather screen (menu, phone, morning, rain coming)
enum WxReason : uint8_t { WXR_ASKED, WXR_MORNING, WXR_RAIN };
void weatherCardShow(uint32_t ms, uint8_t reason);
bool weatherCardShowing(uint32_t now);
bool weatherCardDismiss();
void drawWeatherCard(uint32_t now);
void weatherCardTick(uint32_t now);
int weatherRainSoon(int withinHours);          // hours until rain (chance >= 60%), or -1
void weatherJsonMore(JBuf& j);
void weatherCardMorning(uint32_t now);
void actStop();
void actInterrupt(uint32_t now);
bool actFace(uint32_t now, ExprId& want, uint16_t& fx);
void actDraw(uint32_t now);
void actTick(uint32_t now);
void actStatus();
bool actMusicHold();

// system.cpp - version, status, OTA self-test + rollback
void noteLoopTime(uint32_t ms);
void systemBoot();
void systemTick(uint32_t now, uint32_t frames);
void printStatus();
