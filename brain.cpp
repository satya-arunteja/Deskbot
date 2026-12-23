// brain.cpp - behaviour brain: needs -> mood, affection, memory of what you like,
//             greetings, days together (unlocks), quiet hours, limited attention-seeking.
//             State is saved in flash, so the bot remembers across restarts.
#include "deskbot.h"
#include <Preferences.h>

// ---------------- State ----------------
float energy = 80, social = 70, fun = 60;   // needs, 0..100
float affection = 10;                       // grows slowly with friendly interaction
float annoyance = 0;                        // short-term, from poking (not saved)
uint16_t daysTogether = 0;
uint32_t seekUntil = 0;
ExprId seekExpr = E_LONELY;

static uint8_t likes[E_COUNT];              // how much you responded to each expression
static uint32_t lastDayKey = 0;             // yyyymmdd of the last day we met
static uint32_t lastSeenEpoch = 0;          // for welcome-back across restarts
static uint32_t manualMoodUntil = 0;
static uint32_t moodHoldUntil = 0;
static ExprId lastShown = E_COUNT;
static uint32_t lastShownAt = 0;
static uint32_t lastSave = 0, lastTick = 0, nextSeekCheck = 0;
static uint8_t seeksThisHour = 0;
static int seekHour = -1;
static bool dirty = false, greetedToday = false;
static Preferences bp;

// ---------------- Persistence ----------------
void brainLoad() {
  bp.begin("brain", true);
  energy    = bp.getUChar("energy", 80);
  social    = bp.getUChar("social", 70);
  fun       = bp.getUChar("fun", 60);
  affection = bp.getUChar("affection", 10);
  daysTogether  = bp.getUShort("days", 0);
  lastDayKey    = bp.getULong("dayKey", 0);
  lastSeenEpoch = bp.getULong("seen", 0);
  greetedToday  = bp.getBool("greeted", false);
  if (bp.getBytesLength("likes") == sizeof(likes)) bp.getBytes("likes", likes, sizeof(likes));
  else memset(likes, 0, sizeof(likes));
  bp.end();
  Serial.printf("brain: day %u together, affection %d\n", daysTogether, (int)affection);
}

void brainSave() {
  bp.begin("brain", false);
  bp.putUChar("energy", (uint8_t)energy);
  bp.putUChar("social", (uint8_t)social);
  bp.putUChar("fun", (uint8_t)fun);
  bp.putUChar("affection", (uint8_t)affection);
  bp.putUShort("days", daysTogether);
  bp.putULong("dayKey", lastDayKey);
  bp.putULong("seen", lastSeenEpoch);
  bp.putBool("greeted", greetedToday);
  bp.putBytes("likes", likes, sizeof(likes));
  bp.end();
  dirty = false;
  lastSave = millis();
}

void brainReset() {
  bp.begin("brain", false);
  bp.clear();
  bp.end();
  brainLoad();
  Serial.println("brain: reset to a fresh start");
}

// ---------------- Helpers ----------------
bool inQuiet() {
  struct tm ti;
  if (!nowTm(ti)) return false;
  return inHourWindow(ti.tm_hour, cfg.quiet_on, cfg.quiet_off);
}

static uint32_t todayKey() {
  struct tm ti;
  if (!nowTm(ti)) return 0;
  return (ti.tm_year + 1900) * 10000UL + (ti.tm_mon + 1) * 100UL + ti.tm_mday;
}

uint8_t likeWeight(ExprId e) { return 1 + likes[e] / 5; }

// Morning has started after sunrise (or 06:00 without weather data), until noon
bool morningStarted(const struct tm& ti) {
  int m = ti.tm_hour * 60 + ti.tm_min;
  return m >= sunriseMinutes() && ti.tm_hour < 12;
}

static float clampNeed(float v) { return v < 0 ? 0 : (v > 100 ? 100 : v); }

void brainManualMood() { manualMoodUntil = millis() + 10UL * 60 * 1000; }

// Called whenever the face starts a reaction or idle behaviour
void brainNoteShown(ExprId e) { lastShown = e; lastShownAt = millis(); }

// ---------------- Mood from needs ----------------
static Mood moodFromNeeds() {
  if (annoyance > 60) return ANGRY;
  if (energy < 20)    return SLEEPY;
  if (social < 20)    return SAD;
  if (fun < 20)       return BORED;
  if (social > 60 && fun > 40) return HAPPY;
  return NEUTRAL;
}

// ---------------- Interaction hook (called by input.cpp before reacting) ----------------
// Returns what kind of greeting (if any) this interaction should trigger.
Greeting brainOnInteraction(uint32_t now) {
  Greeting g = GREET_NONE;

  // memory: you reacted within 4 s of an expression -> it becomes more likely
  if (lastShown < E_COUNT && now - lastShownAt < 4000 && likes[lastShown] < 250) {
    likes[lastShown]++;
    Serial.printf("brain: you liked '%s' (%u)\n", EXPRS[lastShown].name, likes[lastShown]);
    lastShown = E_COUNT;
  }

  uint32_t awayMs = now - lastInteraction;
  uint32_t awayEpoch = 0;
  time_t t = time(nullptr);
  if (timeValid() && lastSeenEpoch) awayEpoch = (uint32_t)t - lastSeenEpoch;

  // new calendar day together
  uint32_t dk = todayKey();
  if (dk && dk != lastDayKey) {
    if (lastDayKey) { daysTogether++; affection = clampNeed(affection + 2); }
    lastDayKey = dk;
    greetedToday = false;
    Serial.printf("brain: day %u together\n", daysTogether);
  }

  struct tm ti;
  bool haveTime = nowTm(ti);
  bool quiet = inQuiet();
  if (quiet) {
    g = GREET_SLEEPY;
  } else if (haveTime && !greetedToday && morningStarted(ti)) {
    g = GREET_MORNING;
    greetedToday = true;
  } else if (awayMs > (uint32_t)cfg.welcome_h * 3600000UL ||
             awayEpoch > (uint32_t)cfg.welcome_h * 3600UL) {
    g = GREET_WELCOME;
  }

  // needs respond to being noticed
  social = clampNeed(social + 8);
  fun = clampNeed(fun + 3);
  if (awayMs > 120000) affection = clampNeed(affection + 0.5f);   // a fresh, friendly visit
  if (haveTime) lastSeenEpoch = (uint32_t)t;
  seekUntil = 0;
  dirty = true;
  return g;
}

// ---------------- Per-second tick ----------------
void brainTick(uint32_t now) {
  if (now - lastTick < 1000) return;
  float dtMin = (now - lastTick) / 60000.0f;
  if (lastTick == 0) dtMin = 0;
  lastTick = now;

  bool resting = asleep || attention == AT_NIGHT;
  energy = clampNeed(energy + (resting ? 0.5f : -0.1f) * dtMin);
  if (attention != AT_ACTIVE) social = clampNeed(social - 0.5f * dtMin);
  fun = clampNeed(fun - 0.3f * dtMin);
  annoyance = fmaxf(0, annoyance - 2.0f * dtMin * 60);     // calms down ~2 points per second

  // mood follows the needs, held at least 20 s so it doesn't flicker
  if (now > manualMoodUntil && now > moodHoldUntil) {
    Mood m = moodFromNeeds();
    if (m != mood) {
      mood = m;
      moodHoldUntil = now + 20000;
      Serial.printf("brain: mood -> %s (energy %d, social %d, fun %d)\n", MOOD_NAMES[mood],
                    (int)energy, (int)social, (int)fun);
    }
  }

  // attention-seeking: lonely, you're away 10-90 min, not quiet, limited per hour
  struct tm ti;
  if (nowTm(ti) && ti.tm_hour != seekHour) { seekHour = ti.tm_hour; seeksThisHour = 0; }
  uint32_t away = now - lastInteraction;
  if (now >= nextSeekCheck) {
    nextSeekCheck = now + 5UL * 60 * 1000;
    if (social < 30 && !inQuiet() && attention != AT_NIGHT && !asleep && !userNoSeek() &&
        away > 10UL * 60 * 1000 && away < 90UL * 60 * 1000 &&
        seeksThisHour < cfg.seek_cap && random(100) < 50) {
      static const ExprId SEEK[] = { E_LONELY, E_CURIOUS, E_POUT };
      seekExpr = pickExpr(SEEK, COUNT_OF(SEEK));
      seekUntil = now + 4000;
      seeksThisHour++;
      Serial.printf("brain: looking for you (%s)\n", EXPRS[seekExpr].name);
    }
  }

  if (dirty && now - lastSave > 5UL * 60 * 1000) brainSave();
}

void brainOnGame(bool won) {
  fun = clampNeed(fun + (won ? 15 : 8));
  energy = clampNeed(energy - 2);
  dirty = true;
}

void brainOnPoke(uint8_t streak) {
  annoyance = fminf(100, annoyance + (streak > 3 ? 14 : 4));
  dirty = true;
}

void brainUnlockAll() { daysTogether = 99; dirty = true; Serial.println("brain: all expressions unlocked"); }

void printBrain() {
  Serial.printf("mood:      %s%s\n", MOOD_NAMES[mood], millis() < manualMoodUntil ? " (set by you)" : "");
  Serial.printf("needs:     energy %d, social %d, fun %d\n", (int)energy, (int)social, (int)fun);
  Serial.printf("affection: %d   annoyance: %d\n", (int)affection, (int)annoyance);
  Serial.printf("days:      %u together\n", daysTogether);
  Serial.printf("quiet:     %s\n", inQuiet() ? "yes" : "no");
  Serial.print("liked:     ");
  int shown = 0;
  for (int i = 0; i < E_COUNT; i++)
    if (likes[i]) { Serial.printf("%s(%u) ", EXPRS[i].name, likes[i]); shown++; }
  Serial.println(shown ? "" : "nothing yet");
}
