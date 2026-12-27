// activities.cpp - menu, focus timer, countdown timer, stats, and running the games.
// Long-press on the face opens the menu:  tap = next (quick taps move that many)   long-press = choose
// "Back" item or 15 s without input closes it. One button, so choosing needs the deliberate gesture.
#include "deskbot.h"
#include <Preferences.h>

Mode mode = MODE_FACE;
const char* const MODE_NAMES[] = { "face", "menu", "focus", "timer", "snake", "bricks", "stats", "phone" };

static uint32_t modeStart = 0, lastActInput = 0;
static bool selfPlay = false;                        // the bot started a game on its own
static uint32_t nextSelfPlay = 0;

// ---------------- Stats (saved) ----------------
static Preferences sp;
static uint16_t focusToday = 0, focusTotal = 0, gamesPlayed = 0, snakeBest = 0, bricksBest = 0;
static uint16_t youSnake = 0, youBricks = 0;           // your best scores (played from the phone)
static uint32_t focusDay = 0;

void statsLoad() {
  sp.begin("stats", true);
  focusToday = sp.getUShort("fToday", 0); focusTotal = sp.getUShort("fTotal", 0);
  focusDay = sp.getULong("fDay", 0);      gamesPlayed = sp.getUShort("games", 0);
  snakeBest = sp.getUShort("snake", 0);   bricksBest = sp.getUShort("bricks", 0);
  youSnake = sp.getUShort("ySnake", 0);   youBricks = sp.getUShort("yBricks", 0);
  sp.end();
}

static void statsSave() {
  sp.begin("stats", false);
  sp.putUShort("fToday", focusToday); sp.putUShort("fTotal", focusTotal);
  sp.putULong("fDay", focusDay);      sp.putUShort("games", gamesPlayed);
  sp.putUShort("snake", snakeBest);   sp.putUShort("bricks", bricksBest);
  sp.putUShort("ySnake", youSnake);   sp.putUShort("yBricks", youBricks);
  sp.end();
}

static void countFocusSession() {
  struct tm ti;
  uint32_t dk = nowTm(ti) ? (ti.tm_year + 1900) * 10000UL + (ti.tm_mon + 1) * 100UL + ti.tm_mday : 0;
  if (dk != focusDay) { focusDay = dk; focusToday = 0; }
  focusToday++; focusTotal++;
  statsSave();
}

// ---------------- Menu ----------------
static const char* const MENU_ITEMS[] = { "Focus", "Timer", "Weather", "Snake", "Bricks", "Stats", "Phone", "Wi-Fi", "Back" };
static const uint8_t MENU_COUNT = COUNT_OF(MENU_ITEMS);
static uint8_t menuIdx = 0;

// ---------------- Focus ----------------
static bool focusBreak = false, focusPaused = false;
static uint32_t focusEnd = 0, focusLeft = 0, celebrateUntil = 0, focusBreakAt = 0;
static uint8_t focusRun = 0;

uint32_t focusLeftMs() {
  if (mode != MODE_FOCUS) return 0;
  uint32_t now = millis();
  return focusPaused ? focusLeft : (focusEnd > now ? focusEnd - now : 0);
}

static void focusStartPhase(bool brk) {
  focusBreakAt = 0;
  focusBreak = brk;
  focusPaused = false;
  focusEnd = millis() + (uint32_t)(brk ? cfg.break_min : cfg.focus_min) * 60000UL;
  moodActFocus(!brk && random(100) < cfg.work_focus);  // this session: the bot working, or the big timer
  Serial.printf("focus: %s for %ld min\n", brk ? "break" : "focus", (long)(brk ? cfg.break_min : cfg.focus_min));
}

// ---------------- Timer ----------------
static const uint8_t PRESETS[] = { 1, 3, 5, 10, 15, 20, 30, 45, 60 };
static uint8_t presetIdx = 2;
static bool cdRunning = false, cdPaused = false, cdAlarm = false;
static uint32_t cdEnd = 0, cdLeft = 0, cdTotal = 0, alarmStart = 0;

void startTimer(uint16_t minutes) {
  if (mode != MODE_TIMER) enterMode(MODE_TIMER);
  cdTotal = (uint32_t)minutes * 60000UL;
  cdRunning = true; cdPaused = false; cdAlarm = false;
  cdEnd = millis() + cdTotal;
  Serial.printf("timer: %u min\n", minutes);
}

// ---------------- Mode changes ----------------
void enterMode(Mode m) {
  mode = m;
  modeStart = lastActInput = millis();
  clockShowUntil = 0;
  gameManual = false;                               // games start with the bot playing
  switch (m) {
    case MODE_MENU:   menuIdx = 0; break;
    case MODE_FOCUS:  focusRun = 0; focusStartPhase(false); break;
    case MODE_TIMER:  cdRunning = cdPaused = cdAlarm = false; break;
    case MODE_SNAKE:  snakeStart(); break;
    case MODE_BRICKS: bricksStart(); break;
    case MODE_PHONE:  phoneScreenOpen(); break;
    default: break;
  }
  Serial.printf("mode: %s%s\n", MODE_NAMES[m], selfPlay ? " (playing by itself)" : "");
}

static void exitToFace(ExprId reaction, uint32_t ms) {
  moodActFocus(false);
  mode = MODE_FACE;
  selfPlay = false;
  lastInteraction = millis();
  if (reaction < E_COUNT) playReaction(reaction, ms);
  Serial.println("mode: face");
}

// Game over: gloat on a new best, sulk on a bad run
static void gameOver(bool snakeGame, int score) {
  gamesPlayed++;
  if (gameManual) {                                 // you played: the bot cheers you on
    uint16_t& yours = snakeGame ? youSnake : youBricks;
    uint16_t botBest = snakeGame ? snakeBest : bricksBest;
    bool newBest = score > yours;
    if (newBest) yours = score;
    ExprId r = score > botBest ? E_SHOCKED : newBest ? E_EXCITED : score >= 3 ? E_HAPPY : E_GIGGLE;
    statsSave();
    fun = fminf(100, fun + 10); social = fminf(100, social + 5);
    Serial.printf("game over (you): score %d, your best %u, bot best %u -> %s\n", score, yours, botBest, EXPRS[r].name);
    gameManual = false;
    exitToFace(r, 3000);
    return;
  }
  uint16_t& best = snakeGame ? snakeBest : bricksBest;
  static const ExprId GLOAT[] = { E_PROUD, E_EXCITED, E_LAUGH, E_MISCHIEVOUS };
  static const ExprId SULK[]  = { E_POUT, E_ANNOYED, E_GRUMPY, E_SIGH };
  static const ExprId OKAY[]  = { E_GRATEFUL, E_HAPPY, E_CALM };
  ExprId r;
  bool newBest = score > best;
  if (newBest)             { best = score; r = pickExpr(GLOAT, COUNT_OF(GLOAT)); }
  else if (score < best / 3 || score < 3) r = pickExpr(SULK, COUNT_OF(SULK));
  else                     r = pickExpr(OKAY, COUNT_OF(OKAY));
  statsSave();
  brainOnGame(newBest);
  Serial.printf("game over: score %d, best %u%s -> %s\n", score, best, newBest ? " (new best!)" : "", EXPRS[r].name);
  exitToFace(r, 3000);
}

// ---------------- Input while in a mode ----------------
bool activityEvent(uint8_t e, uint8_t clicks) {
  if (mode == MODE_FACE) return false;
  uint32_t now = millis();
  lastActInput = now;
  if (e == EV_HOLD) { exitToFace(E_COUNT, 0); return false; }   // hold still means sleep

  switch (mode) {
    case MODE_MENU:
      if (e == EV_TAP || e == EV_DTAP || e == EV_TTAP || e == EV_POKES)       // every tap moves one item
        menuIdx = (menuIdx + max((uint8_t)1, clicks)) % MENU_COUNT;
      else if (e == EV_LONG) {                                                // long press = choose
        switch (menuIdx) {
          case 0: enterMode(MODE_FOCUS);  break;
          case 1: enterMode(MODE_TIMER);  break;
          case 2: exitToFace(E_COUNT, 0); weatherCardShow(12000, WXR_ASKED); break;
          case 3: enterMode(MODE_SNAKE);  break;
          case 4: enterMode(MODE_BRICKS); break;
          case 5: enterMode(MODE_STATS);  break;
          case 6: enterMode(MODE_PHONE);  break;
          case 7: exitToFace(E_COUNT, 0); portalRequested = true; break;
          default: exitToFace(E_COUNT, 0); break;
        }
      }
      break;

    case MODE_FOCUS:
      if (e == EV_TAP) {
        if (focusPaused) { focusEnd = now + focusLeft; focusPaused = false; Serial.println("focus: resumed"); }
        else { focusLeft = focusEnd - now; focusPaused = true; Serial.println("focus: paused"); }
      } else if (e == EV_DTAP) {
        focusEnd = now;                                   // skip to the next phase
      } else if (e == EV_LONG) {
        exitToFace(focusRun > 0 ? E_PROUD : E_CALM, 2500);
      }
      break;

    case MODE_TIMER:
      if (cdAlarm) { cdAlarm = false; exitToFace(E_JOY, 2000); break; }
      if (!cdRunning) {
        if (e == EV_TAP) presetIdx = (presetIdx + 1) % COUNT_OF(PRESETS);
        else if (e == EV_DTAP) startTimer(PRESETS[presetIdx]);
        else if (e == EV_LONG) exitToFace(E_COUNT, 0);
      } else {
        if (e == EV_TAP) {
          if (cdPaused) { cdEnd = now + cdLeft; cdPaused = false; }
          else { cdLeft = cdEnd - now; cdPaused = true; }
        } else if (e == EV_LONG) { cdRunning = false; exitToFace(E_COUNT, 0); }
      }
      break;

    case MODE_SNAKE:
    case MODE_BRICKS:
      if (e == EV_LONG) { exitToFace(E_COUNT, 0); }
      else { fun = fminf(100, fun + 2); playReaction(E_EXCITED, 600); Serial.println("game: you cheered"); }
      break;

    case MODE_STATS:
    case MODE_PHONE:
      exitToFace(E_COUNT, 0);
      break;
    default: break;
  }
  return true;
}

// ---------------- Per-frame logic ----------------
void activityTick(uint32_t now) {
  // the bot entertains itself with a game when bored (not in quiet hours)
  if (mode == MODE_FACE && cfg.self_play && scene == SC_FACE && mood == BORED && !asleep && !actRunning() &&
      attention != AT_NIGHT && !inQuiet() && now > nextSelfPlay && now > 120000) {
    nextSelfPlay = now + 30UL * 60 * 1000;
    selfPlay = true;
    enterMode(random(2) ? MODE_SNAKE : MODE_BRICKS);
  }

  switch (mode) {
    case MODE_MENU:
      if (now - lastActInput > 15000) exitToFace(E_COUNT, 0);
      break;
    case MODE_STATS:
      if (now - lastActInput > 10000) exitToFace(E_COUNT, 0);
      break;
    case MODE_PHONE:
      if (now - lastActInput > 60000) exitToFace(E_COUNT, 0);
      break;
    case MODE_FOCUS:
      if (focusBreakAt && now >= focusBreakAt) { focusBreakAt = 0; focusStartPhase(true); break; }
      if (!focusBreakAt && !focusPaused && now >= focusEnd) {
        if (!focusBreak) {
          focusRun++; countFocusSession(); celebrateUntil = now + 3000;
          if (moodActFocusView()) { moodActCelebrate(); focusBreakAt = now + 1900; }   // hop + confetti first
          else focusStartPhase(true);
        }
        else             { celebrateUntil = now + 2000; focusStartPhase(false); }
      }
      break;
    case MODE_TIMER:
      if (cdRunning && !cdPaused && !cdAlarm && now >= cdEnd) {
        cdAlarm = true; alarmStart = now;
        if (asleep) { asleep = false; u8g2.setPowerSave(0); }
        Serial.println("timer: done!");
      }
      if (cdAlarm && now - alarmStart > 60000) { cdAlarm = false; exitToFace(E_SURPRISED, 2000); }
      if (!cdRunning && now - lastActInput > 30000) exitToFace(E_COUNT, 0);
      break;
    case MODE_SNAKE: {
      int score;
      if (snakeTick(now, &score)) gameOver(true, score);
      else if (selfPlay && !gameManual && now - modeStart > 60000) gameOver(true, score);
      break;
    }
    case MODE_BRICKS: {
      int score, ev;
      if (bricksTick(now, &score, &ev)) gameOver(false, score);
      else if (selfPlay && !gameManual && now - modeStart > 60000) gameOver(false, score);
      break;
    }
    default: break;
  }
}

// brightness wanted by the current mode (0 = let attention decide)
uint8_t activityBrightness() {
  if (mode == MODE_FACE) return 0;
  if (mode == MODE_TIMER && cdAlarm) return cfg.bright;
  if (mode == MODE_FOCUS && millis() > celebrateUntil) return cfg.bright_idle;
  if (mode == MODE_PHONE) return min((int32_t)160, cfg.bright);   // a bit softer so the QR code doesn't glow
  if (selfPlay) return cfg.bright_idle;
  return cfg.bright;
}

// ---------------- Drawing ----------------
static void drawBigTime(uint32_t msLeft, int y) {
  uint32_t s = (msLeft + 999) / 1000;
  char b[8];
  snprintf(b, sizeof(b), "%02lu:%02lu", (unsigned long)(s / 60), (unsigned long)(s % 60));
  u8g2.setFont(u8g2_font_logisoso24_tn);
  u8g2.drawStr((128 - u8g2.getStrWidth(b)) / 2, y, b);
}

static void drawMiniEyes(int x, int y, bool closed) {
  int h = (closed || blinking) ? 2 : 6;
  u8g2.drawRBox(x, y + (6 - h) / 2, 8, h, h > 4 ? 2 : 0);
  u8g2.drawRBox(x + 12, y + (6 - h) / 2, 8, h, h > 4 ? 2 : 0);
}

static void drawBar(uint32_t total, uint32_t left) {
  u8g2.drawFrame(8, 56, 112, 5);
  uint32_t done = total > left ? total - left : 0;
  u8g2.drawBox(9, 57, (int)(110UL * done / max(total, (uint32_t)1)), 3);
}

void renderMode(uint32_t now) {
  char b[32];
  switch (mode) {
    case MODE_MENU: {
      u8g2.setFont(u8g2_font_5x7_tf);
      u8g2.drawStr(2, 8, "MENU");
      drawMiniEyes(104, 1, false);
      u8g2.setFont(u8g2_font_helvB14_tf);
      const char* item = MENU_ITEMS[menuIdx];
      u8g2.drawStr((128 - u8g2.getStrWidth(item)) / 2, 38, item);
      for (uint8_t i = 0; i < MENU_COUNT; i++) {
        int x = 64 - MENU_COUNT * 4 + i * 8;
        if (i == menuIdx) u8g2.drawDisc(x, 52, 2); else u8g2.drawCircle(x, 52, 1);
      }
      u8g2.setFont(u8g2_font_4x6_tf);
      u8g2.drawStr(2, 63, "tap: next    long press: OK");
      break;
    }
    case MODE_FOCUS: {
      uint32_t total = (uint32_t)(focusBreak ? cfg.break_min : cfg.focus_min) * 60000UL;
      uint32_t left = focusPaused ? focusLeft : (focusEnd > now ? focusEnd - now : 0);
      u8g2.setFont(u8g2_font_5x7_tf);
      snprintf(b, sizeof(b), "%s %u", focusBreak ? "BREAK" : "FOCUS", focusRun + (focusBreak ? 0 : 1));
      u8g2.drawStr(2, 8, b);
      if (focusPaused && (now / 500) % 2) u8g2.drawStr(50, 8, "paused");
      drawMiniEyes(104, 1, focusBreak);
      drawBigTime(left, 44);
      drawBar(total, left);
      if (now < celebrateUntil) {
        int s = 1 + (int)(3 * fabsf(sinf(now * 0.01f)));
        drawSparkle(12, 30, s); drawSparkle(116, 30, s);
      }
      break;
    }
    case MODE_TIMER: {
      u8g2.setFont(u8g2_font_5x7_tf);
      u8g2.drawStr(2, 8, "TIMER");
      drawMiniEyes(104, 1, false);
      if (cdAlarm) {
        if ((now / 250) % 2) {
          u8g2.setFont(u8g2_font_helvB14_tf);
          u8g2.drawStr((128 - u8g2.getStrWidth("Time's up!")) / 2, 38, "Time's up!");
        }
        drawSparkle(14, 50, 3); drawSparkle(114, 50, 3);
      } else if (!cdRunning) {
        snprintf(b, sizeof(b), "%u min", PRESETS[presetIdx]);
        u8g2.setFont(u8g2_font_helvB14_tf);
        u8g2.drawStr((128 - u8g2.getStrWidth(b)) / 2, 38, b);
        u8g2.setFont(u8g2_font_4x6_tf);
        u8g2.drawStr(2, 63, "tap:change  2x:start  hold:back");
      } else {
        uint32_t total = cdTotal;
        uint32_t left = cdPaused ? cdLeft : (cdEnd > now ? cdEnd - now : 0);
        drawBigTime(left, 44);
        drawBar(total, left);
        if (cdPaused && (now / 500) % 2) { u8g2.setFont(u8g2_font_5x7_tf); u8g2.drawStr(50, 8, "paused"); }
      }
      break;
    }
    case MODE_SNAKE:  snakeDraw(now);  break;
    case MODE_BRICKS: bricksDraw(now); break;
    case MODE_PHONE:  drawPhoneScreen(now); break;
    case MODE_STATS: {
      u8g2.setFont(u8g2_font_5x7_tf);
      u8g2.drawStr(2, 8, "STATS");
      drawMiniEyes(104, 1, false);
      snprintf(b, sizeof(b), "Days together  %u", daysTogether);  u8g2.drawStr(2, 20, b);
      snprintf(b, sizeof(b), "Focus today    %u", focusToday);    u8g2.drawStr(2, 29, b);
      snprintf(b, sizeof(b), "Focus total    %u", focusTotal);    u8g2.drawStr(2, 38, b);
      snprintf(b, sizeof(b), "Games played   %u", gamesPlayed);   u8g2.drawStr(2, 47, b);
      snprintf(b, sizeof(b), "Best  snake %u  bricks %u", snakeBest, bricksBest); u8g2.drawStr(2, 56, b);
      break;
    }
    default: break;
  }
}

// ---------------- Phone control ----------------
void setGameManual(bool on) {
  if (mode != MODE_SNAKE && mode != MODE_BRICKS) return;
  gameManual = on;
  lastActInput = millis();
  if (on) selfPlay = false;                         // no 60 s limit while you play
  Serial.printf("game: %s\n", on ? "you have control" : "bot plays");
}

void gameJson(JBuf& j) {
  bool on = mode == MODE_SNAKE || mode == MODE_BRICKS;
  j.key("game"); j.raw("{");
  j.kb("on", on);
  j.kv("type", mode == MODE_SNAKE ? "snake" : mode == MODE_BRICKS ? "bricks" : "none");
  j.kb("manual", gameManual);
  j.kv("score", (long)(mode == MODE_SNAKE ? snakeScoreNow() : mode == MODE_BRICKS ? bricksScoreNow() : 0));
  j.kv("botSnake", (long)snakeBest); j.kv("botBricks", (long)bricksBest);
  j.kv("youSnake", (long)youSnake);  j.kv("youBricks", (long)youBricks);
  j.raw("}");
  j.key("focus"); j.raw("{");
  j.kv("today", (long)focusToday); j.kv("total", (long)focusTotal); j.kv("games", (long)gamesPlayed);
  bool timing = mode == MODE_FOCUS || (mode == MODE_TIMER && cdRunning);
  uint32_t now = millis(), left = 0;
  if (mode == MODE_FOCUS) left = focusPaused ? focusLeft : (focusEnd > now ? focusEnd - now : 0);
  else if (mode == MODE_TIMER && cdRunning) left = cdPaused ? cdLeft : (cdEnd > now ? cdEnd - now : 0);
  j.kb("running", timing);
  j.kv("left", (long)(left / 1000));
  j.kb("brk", mode == MODE_FOCUS && focusBreak);
  j.raw("}");
}
