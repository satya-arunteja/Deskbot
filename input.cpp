// input.cpp - BOOT button gestures, Serial commands, sleep
#include "deskbot.h"
#include <WiFi.h>

bool asleep = false;

// ---------------- Sleep ----------------
void goToSleep() {
  if (scene == SC_FACE && !portalActive && !asleep) {     // lie down in bed first; the screen goes off after
    if (!bedRunning()) bedStart(BED_NOW);
    return;
  }
  brainSave();
  asleep = true;
  u8g2.setPowerSave(1);
  Serial.println("sleep: screen off (any input wakes)");
}

void wakeUp() {
  if (bedRunning()) { bedWakeNow(); return; }
  asleep = false;
  u8g2.setContrast(0);
  u8g2.setPowerSave(0);
  fullIntro = false;
  openK = 0.06f;
  goScene(SC_WAKE);
  Serial.println("sleep: waking up");
}

// ---------------- Events ----------------
void handleEvent(uint8_t e, uint8_t clicks) {
  uint32_t now = millis();
  if (bedRunning()) {                         // in bed: a touch wakes it gently (at night: a sleepy peek)
    if (e == EV_HOLD) return;
    Greeting g = brainOnInteraction(now);
    lastInteraction = now; forceNight = false;
    bedTouch(now, g);
    return;
  }
  if (catRunning() && (e == EV_TAP || e == EV_DTAP || e == EV_TTAP || e == EV_POKES)) {   // petting Chinnu
    brainOnInteraction(now); lastInteraction = now;
    catInterrupt(now);
    return;
  }
  actInterrupt(now);                          // a touch politely ends an act
  if (messageDismiss()) return;               // a tap closes a phone message
  if (weatherCardDismiss()) { lastInteraction = now; return; }   // ...and the weather screen
  Greeting g = brainOnInteraction(now);       // memory + greetings, before lastInteraction moves
  lastInteraction = now;
  forceNight = false;
  if (asleep) {
    if (cfg.greet && g == GREET_MORNING) { hiText = "Morning!"; hiPending = true; }
    if (cfg.greet && g == GREET_WELCOME) { hiText = "Hey!"; hiPending = true; }
    wakeUp();
    return;
  }
  if (activityEvent(e, clicks)) return;                // menu / focus / timer / games handle their own input
  if (cfg.greet && scene == SC_FACE && mode == MODE_FACE && e != EV_HOLD) {
    if (g == GREET_MORNING) { hiText = "Morning!"; goScene(SC_HI); weatherCardMorning(now); Serial.println("greet: good morning"); return; }
    if (g == GREET_WELCOME) { hiText = routineOnTime(now) ? "On time!" : "Hey!"; goScene(SC_HI); weatherCardMorning(now); Serial.println("greet: welcome back"); return; }
    if (g == GREET_SLEEPY && e == EV_TAP) { playReaction(E_YAWN, 2200); Serial.println("greet: quiet hours, sleepy"); return; }
  }
  if (scene != SC_FACE) { goScene(SC_FACE); Serial.println("event: intro skipped"); return; }
  stopSlideshow();
  switch (e) {
    case EV_TAP:   onTap(now, 1); break;
    case EV_POKES: onTap(now, clicks); break;
    case EV_DTAP:  onDoubleTap(now); break;
    case EV_TTAP:  onTripleTap(now); break;
    case EV_LONG:  enterMode(MODE_MENU); break;
    case EV_HOLD:
      Serial.println("event: hold -> sleep");
      goToSleep();
      break;
  }
}

// BOOT button: debounced. 1/2/3 quick clicks = tap/double/triple, 4+ = pokes,
// press 0.6-2.5 s = long press, hold 2.5 s = sleep.
void pollButton() {
  static bool lastRaw = HIGH, stable = HIGH, longFired = false;
  static uint32_t lastChange = 0, pressStart = 0, lastRelease = 0;
  static uint8_t clicks = 0;
  uint32_t now = millis();
  bool raw = digitalRead(PIN_BTN);

  if (raw != lastRaw) { lastRaw = raw; lastChange = now; }
  if (now - lastChange > 25 && raw != stable) {
    stable = raw;
    if (stable == LOW) { pressStart = now; longFired = false; }
    else if (!longFired) {
      if (now - pressStart >= 600) handleEvent(EV_LONG);   // released after a long press
      else { clicks++; lastRelease = now; }
    }
  }
  if (stable == LOW && !longFired && now - pressStart > 2500) {
    longFired = true; clicks = 0;
    handleEvent(EV_HOLD);
  }
  if (clicks > 0 && stable == HIGH && now - lastRelease > 300) {
    if (clicks == 1)      handleEvent(EV_TAP);
    else if (clicks == 2) handleEvent(EV_DTAP);
    else if (clicks == 3) handleEvent(EV_TTAP);
    else                  handleEvent(EV_POKES, clicks);
    clicks = 0;
  }
}

// ---------------- Serial commands ----------------
static void printHelp() {
  Serial.println("commands:");
  Serial.println("  mood neutral|happy|sad|sleepy|angry|bored");
  Serial.println("  tap | dtap | ttap | long | hold | poke <n>   (fake button gestures)");
  Serial.println("  clock | time               (show clock / print time)");
  Serial.println("  test idle | test clock | test night   (skip the waiting)");
  Serial.println("  replay | hi | sleep | wake | fps | wifi | help");
  Serial.println("  status | config | get <key> | set <key> <value> | config reset | reboot");
  Serial.println("  expr list | expr <number|name> [seconds] | expr all (slideshow) | expr off");
  Serial.println("  you [busy|tired|happy|low|none]   your mood (4 h)");
  Serial.println("  routine | routine reset          what it learned about your day / forget it");
  Serial.println("  cat [sit|nap|play|jump|snub] | cat name <name>   Chinnu visits");
  Serial.println("  act | act music | act sky [clear|cloudy|rain|storm|fog|hot|night] | act work [front|side] | act coffee | act nap | act bed | act wake | act stop | peek");
  Serial.println("  spotify | spotify now");
  Serial.println("  phone (QR code) | pin | phone newpin | msg <text> | msg off | name [text] | name reset");
  Serial.println("  brain | brain save | brain reset | unlock all");
  Serial.println("  menu | focus | timer <min> | snake | bricks | stats | face | weather | weather now");
  Serial.println("  wifi setup (phone setup page) | wifi forget");
}

void runCommand(char* cmd) {
  lastInteraction = millis();
  forceNight = false;

  if (!strcmp(cmd, "help")) { printHelp(); }
  else if (!strncmp(cmd, "mood ", 5)) {
    for (uint8_t i = 0; i < MOOD_COUNT; i++) {
      if (!strcmp(cmd + 5, MOOD_NAMES[i])) {
        if (asleep) { asleep = false; u8g2.setPowerSave(0); }
        if (scene != SC_FACE) goScene(SC_FACE);
        mood = (Mood)i; reactionUntil = 0; clockShowUntil = 0; stopSlideshow();
        brainManualMood();
        Serial.printf("mood: %s\n", MOOD_NAMES[i]);
        return;
      }
    }
    Serial.println("unknown mood - type 'help'");
  }
  else if (!strcmp(cmd, "tap"))    handleEvent(EV_TAP);
  else if (!strcmp(cmd, "dtap"))   handleEvent(EV_DTAP);
  else if (!strcmp(cmd, "long"))   handleEvent(EV_LONG);
  else if (!strcmp(cmd, "ttap"))   handleEvent(EV_TTAP);
  else if (!strcmp(cmd, "hold"))   handleEvent(EV_HOLD);
  else if (!strncmp(cmd, "poke ", 5)) {
    int n = constrain(atoi(cmd + 5), 1, 16);
    handleEvent(n == 1 ? EV_TAP : n == 2 ? EV_DTAP : n == 3 ? EV_TTAP : EV_POKES, n);
  }
  else if (!strcmp(cmd, "clock"))  handleEvent(EV_DTAP);
  else if (!strcmp(cmd, "time")) {
    struct tm ti;
    if (nowTm(ti)) {
      char b[32];
      strftime(b, sizeof(b), "%a %d %b %Y %H:%M:%S", &ti);
      Serial.printf("time: %s\n", b);
    } else Serial.println("time: not synced yet (needs Wi-Fi)");
  }
  else if (!strcmp(cmd, "test idle"))  { lastInteraction = millis() - cfg.idle_s * 1000UL;  Serial.println("test: idle"); }
  else if (!strcmp(cmd, "test clock")) { lastInteraction = millis() - cfg.clock_s * 1000UL; Serial.println("test: clock"); }
  else if (!strcmp(cmd, "test night")) { forceNight = true; lastInteraction = millis() - cfg.idle_s * 1000UL; Serial.println("test: night"); }
  else if (!strcmp(cmd, "status"))       printStatus();
  else if (!strcmp(cmd, "brain"))        printBrain();
  else if (!strcmp(cmd, "menu"))         { if (scene != SC_FACE) goScene(SC_FACE); enterMode(MODE_MENU); }
  else if (!strcmp(cmd, "focus"))        { if (scene != SC_FACE) goScene(SC_FACE); enterMode(MODE_FOCUS); }
  else if (!strcmp(cmd, "snake"))        { if (scene != SC_FACE) goScene(SC_FACE); enterMode(MODE_SNAKE); }
  else if (!strcmp(cmd, "bricks"))       { if (scene != SC_FACE) goScene(SC_FACE); enterMode(MODE_BRICKS); }
  else if (!strcmp(cmd, "stats"))        { if (scene != SC_FACE) goScene(SC_FACE); enterMode(MODE_STATS); }
  else if (!strcmp(cmd, "face"))         { mode = MODE_FACE; }
  else if (!strncmp(cmd, "timer", 5)) {
    if (scene != SC_FACE) goScene(SC_FACE);
    int m = atoi(cmd + 5);
    if (m > 0) startTimer(constrain(m, 1, 600));
    else { enterMode(MODE_TIMER); Serial.println("timer: tap the button to pick, double-tap to start"); }
  }
  else if (!strcmp(cmd, "wifi setup"))   { portalRequested = true; }
  else if (!strcmp(cmd, "wifi forget"))  forgetWifi();
  else if (!strcmp(cmd, "act sky"))      skyStart("", millis());
  else if (!strncmp(cmd, "act work", 8) || !strcmp(cmd, "act coffee")) { if (mode != MODE_FACE) mode = MODE_FACE; moodActStart(cmd + 4, millis()); }
  else if (!strncmp(cmd, "act sky ", 8))  skyStart(cmd + 8, millis());
  else if (!strcmp(cmd, "act music"))    { if (scene != SC_FACE) goScene(SC_FACE); actStartMusic(millis()); }
  else if (!strcmp(cmd, "act stop"))     { if (bedRunning()) bedWakeNow(); else { actStop(); Serial.println("act: stopped"); } }
  else if (!strcmp(cmd, "act nap"))      bedStart(BED_NAP);
  else if (!strcmp(cmd, "act bed"))      bedStart(BED_NIGHT);
  else if (!strcmp(cmd, "act wake"))     wakeUp();
  else if (!strcmp(cmd, "peek"))         { if (scene != SC_FACE) goScene(SC_FACE); playReaction(E_CURIOUS, 2500); oneEyePeek(2500); }
  else if (!strcmp(cmd, "spotify"))      spotifyStatus();
  else if (!strcmp(cmd, "spotify now"))  spotifyRefresh();
  else if (!strcmp(cmd, "act"))          actStatus();
  else if (!strncmp(cmd, "msg ", 4)) {
    if (!strcmp(cmd + 4, "off")) messageDismiss();
    else showMessage(cmd + 4, 10);
  }
  else if (!strcmp(cmd, "phone"))        { if (scene != SC_FACE) goScene(SC_FACE); enterMode(MODE_PHONE); }
  else if (!strcmp(cmd, "phone newpin")) phoneNewPin();
  else if (!strcmp(cmd, "name"))         Serial.printf("name: %s\n", botName());
  else if (!strcmp(cmd, "name reset"))   setBotName(BOT_NAME);
  else if (!strncmp(cmd, "you ", 4))     setUserMood(cmd + 4);
  else if (!strcmp(cmd, "routine"))      routinePrint();
  else if (!strcmp(cmd, "cat"))          catStart("", millis());
  else if (!strncmp(cmd, "cat name ", 9)) setCatName(cmd + 9);
  else if (!strncmp(cmd, "cat ", 4))     catStart(cmd + 4, millis());
  else if (!strcmp(cmd, "routine reset")) routineReset();
  else if (!strcmp(cmd, "you"))          Serial.printf("you: %s (%ld min left)\n", userMoodName(), userMoodMinutesLeft());
  else if (!strncmp(cmd, "name ", 5))    { if (!setBotName(cmd + 5)) Serial.println("name: needs at least one letter"); }
  else if (!strcmp(cmd, "pin"))          Serial.printf("phone: %s, PIN %u%s\n", phoneUrl(), phonePin(), cfg.phone_pin ? "" : " (not required)");
  else if (!strcmp(cmd, "weather now"))  { weatherRefresh(); Serial.println("weather: refreshing..."); }
  else if (!strcmp(cmd, "weather show")) weatherCardShow(12000, WXR_ASKED);
  else if (!strcmp(cmd, "weather rain")) weatherCardShow(10000, WXR_RAIN);
  else if (!strcmp(cmd, "weather")) {
    if (!weatherConfigured()) Serial.println("weather: off - add WEATHER_LAT / WEATHER_LON to secrets.h");
    else if (!weather.valid) Serial.println("weather: no data yet");
    else Serial.printf("weather: %.0f C, %s, %s, sunrise %02d:%02d, sunset %02d:%02d\n", weather.tempC,
                       weatherName(weather.cat), weather.isDay ? "day" : "night",
                       weather.sunriseMin / 60, weather.sunriseMin % 60, weather.sunsetMin / 60, weather.sunsetMin % 60);
  }
  else if (!strcmp(cmd, "brain save"))   { brainSave(); Serial.println("brain: saved"); }
  else if (!strcmp(cmd, "brain reset"))  brainReset();
  else if (!strcmp(cmd, "unlock all"))   brainUnlockAll();
  else if (!strcmp(cmd, "expr list"))    listExprs();
  else if (!strcmp(cmd, "expr all"))     { if (scene != SC_FACE) goScene(SC_FACE); startSlideshow(); Serial.println("expr: slideshow, 2.5 s each (any input stops)"); }
  else if (!strcmp(cmd, "expr off"))     { stopSlideshow(); reactionUntil = 0; }
  else if (!strncmp(cmd, "expr ", 5)) {
    char name[20]; int secs = 4;
    int n = sscanf(cmd + 5, "%19s %d", name, &secs);
    int id = (n >= 1) ? findExpr(name) : -1;
    if (id < 0) Serial.println("unknown expression - type 'expr list'");
    else {
      if (asleep) { asleep = false; u8g2.setPowerSave(0); }
      if (scene != SC_FACE) goScene(SC_FACE);
      stopSlideshow(); clockShowUntil = 0;
      playReaction((ExprId)id, (uint32_t)constrain(secs, 1, 600) * 1000UL);
      Serial.printf("expr %d: %s\n", id + 1, EXPRS[id].name);
    }
  }
  else if (!strcmp(cmd, "config"))       printSettings();
  else if (!strcmp(cmd, "config reset")) { resetSettings(); Serial.println("config: back to defaults"); }
  else if (!strcmp(cmd, "reboot"))       { brainSave(); Serial.println("rebooting..."); delay(100); ESP.restart(); }
  else if (!strncmp(cmd, "get ", 4)) {
    int32_t v;
    if (getSetting(cmd + 4, v)) Serial.printf("%s = %ld\n", cmd + 4, (long)v);
    else Serial.println("unknown key - type 'config'");
  }
  else if (!strncmp(cmd, "set ", 4)) {
    char key[24]; long v;
    if (sscanf(cmd + 4, "%23s %ld", key, &v) == 2 && setSetting(key, v)) {
      int32_t now; getSetting(key, now);
      Serial.printf("%s = %ld (saved)\n", key, (long)now);
    } else Serial.println("usage: set <key> <value>  - type 'config' for keys");
  }
  else if (!strcmp(cmd, "sleep"))  goToSleep();
  else if (!strcmp(cmd, "wake"))   wakeUp();
  else if (!strcmp(cmd, "replay")) {
    asleep = false; u8g2.setPowerSave(0); u8g2.setContrast(0);
    fullIntro = true; openK = 0.06f; hiText = "Hi!"; goScene(SC_WAKE);
  }
  else if (!strcmp(cmd, "hi"))     { if (asleep) { asleep = false; u8g2.setPowerSave(0); } hiText = "Hi!"; goScene(SC_HI); }
  else if (!strcmp(cmd, "fps"))    Serial.printf("fps: %lu\n", (unsigned long)fpsValue);
  else if (!strcmp(cmd, "wifi")) {
    if (WiFi.status() == WL_CONNECTED)
      Serial.printf("wifi: %s, IP %s, signal %d dBm\n", WiFi.SSID().c_str(),
                    WiFi.localIP().toString().c_str(), WiFi.RSSI());
    else Serial.println("wifi: not connected (retrying in background)");
  }
  else Serial.println("unknown command - type 'help'");
}

void readSerial() {
  static char buf[64];
  static uint8_t len = 0;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (len) { buf[len] = 0; runCommand(buf); len = 0; }
    } else if (len < sizeof(buf) - 1) {
      buf[len++] = c;
    }
  }
}
