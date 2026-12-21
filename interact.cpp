// interact.cpp - interaction vocabulary: what each gesture means in each mood,
//                poke escalation, petting, easter eggs.
#include "deskbot.h"

// ---------------- Reaction tables: single tap, per mood (>= 3 options each) ----------------
static const ExprId TAP_NEUTRAL[] = { E_HAPPY, E_JOY, E_WINK, E_CURIOUS, E_SURPRISED };
static const ExprId TAP_HAPPY[]   = { E_JOY, E_LAUGH, E_GIGGLE, E_WINK, E_GRATEFUL, E_EXCITED };
static const ExprId TAP_SAD[]     = { E_GRATEFUL, E_POUT, E_HAPPY, E_EMBARRASSED };
static const ExprId TAP_SLEEPY[]  = { E_YAWN, E_DROWSY, E_SURPRISED, E_DOZING };
static const ExprId TAP_ANGRY[]   = { E_GRUMPY, E_ANNOYED, E_UNIMPRESSED, E_POUT };
static const ExprId TAP_BORED[]   = { E_CURIOUS, E_EXCITED, E_HAPPY, E_MISCHIEVOUS };

// escalation when poked repeatedly
static const ExprId POKE_LIGHT[]  = { E_GIGGLE, E_SURPRISED, E_EMBARRASSED, E_LAUGH };
static const ExprId POKE_MEDIUM[] = { E_ANNOYED, E_POUT, E_GRUMPY, E_SKEPTICAL };
static const ExprId POKE_HEAVY[]  = { E_FURIOUS, E_ANGRY };
static const ExprId HUFF[]        = { E_GRUMPY, E_UNIMPRESSED, E_ANNOYED };
static const ExprId PETTED[]      = { E_LOVE, E_GRATEFUL, E_JOY };
static const ExprId HUGGED[]      = { E_GRATEFUL, E_LOVE, E_EMBARRASSED };

static uint32_t tapTimes[16];
static uint8_t tapHead = 0;
static uint32_t lastSingleTap = 0, grumpyUntil = 0;
static uint8_t petCount = 0;
static uint32_t peekabooAt = 0;

static void addTaps(uint32_t now, uint8_t n) {
  for (uint8_t i = 0; i < n; i++) { tapTimes[tapHead] = now; tapHead = (tapHead + 1) % 16; }
}

static uint8_t tapStreak(uint32_t now) {                 // taps in the last 3 s
  uint8_t c = 0;
  for (uint8_t i = 0; i < 16; i++) if (tapTimes[i] && now - tapTimes[i] < 3000) c++;
  return c;
}

static void react(const ExprId* list, uint8_t n, uint32_t ms, const char* why) {
  ExprId r = pickExpr(list, n);
  playReaction(r, ms + random(-200, 400));
  Serial.printf("react: %s -> %s\n", why, EXPRS[r].name);
}

static bool isMagicMinute() {                            // 11:11, 10:10, 12:12 ...
  struct tm ti;
  if (!nowTm(ti)) return false;
  return displayHour(ti) == ti.tm_min;
}

// ---------------- Gestures (scene is SC_FACE, not asleep) ----------------
void onTap(uint32_t now, uint8_t clicks) {
  addTaps(now, clicks);
  uint8_t streak = tapStreak(now);

  if (clockK > 0.0f && clicks == 1) { clockShowUntil = 0; Serial.println("react: tap -> back to face"); }

  // easter egg: exactly 7 quick taps -> dizzy
  if (clicks == 7) {
    playReaction(E_DIZZY, 3000);
    Serial.println("react: 7 taps -> dizzy (easter egg)");
    return;
  }

  // still grumpy from too much poking: just huff
  if (now < grumpyUntil) { react(HUFF, COUNT_OF(HUFF), 1500, "still grumpy"); return; }

  if (streak >= 3) {
    brainOnPoke(streak);
    if (streak >= 8 || annoyance > 60) {
      react(POKE_HEAVY, COUNT_OF(POKE_HEAVY), 2500, "poked too much");
      grumpyUntil = now + 20000;
    } else if (streak >= 5) {
      react(POKE_MEDIUM, COUNT_OF(POKE_MEDIUM), 1800, "keeps poking");
    } else {
      react(POKE_LIGHT, COUNT_OF(POKE_LIGHT), 1500, "poke poke");
    }
    petCount = 0;
    return;
  }

  // steady, gentle taps 1-4 s apart = petting
  uint32_t gap = now - lastSingleTap;
  lastSingleTap = now;
  petCount = (gap > 900 && gap < 4000) ? petCount + 1 : 1;
  if (petCount >= 4) {
    react(PETTED, COUNT_OF(PETTED), 2500, "petted");
    affection = fminf(100, affection + 1);
    petCount = 0;
    return;
  }

  switch (mood) {
    case HAPPY:  react(TAP_HAPPY,   COUNT_OF(TAP_HAPPY),   1500, "tap (happy)");  break;
    case SAD:    react(TAP_SAD,     COUNT_OF(TAP_SAD),     1800, "tap (sad)");    break;
    case SLEEPY: react(TAP_SLEEPY,  COUNT_OF(TAP_SLEEPY),  1800, "tap (sleepy)"); break;
    case ANGRY:  react(TAP_ANGRY,   COUNT_OF(TAP_ANGRY),   1500, "tap (angry)");  break;
    case BORED:  react(TAP_BORED,   COUNT_OF(TAP_BORED),   1500, "tap (bored)");  break;
    default:     react(TAP_NEUTRAL, COUNT_OF(TAP_NEUTRAL), 1500, "tap");          break;
  }
}

void onDoubleTap(uint32_t now) {
  addTaps(now, 2);
  if (!timeValid()) { Serial.println("react: double-tap -> time not synced yet"); return; }
  clockShowUntil = now + SHOW_CLOCK_MS;
  if (isMagicMinute()) {                                 // easter egg: make a wish
    chimeUntil = now + SHOW_CLOCK_MS;
    playReaction(E_EXCITED, SHOW_CLOCK_MS);
    Serial.println("react: double-tap at a magic minute -> make a wish (easter egg)");
  } else {
    Serial.println("react: double-tap -> show clock");
  }
}

void onTripleTap(uint32_t now) {                         // peekaboo
  addTaps(now, 3);
  playReaction(E_SLEEPING, 900);
  peekabooAt = now + 900;
  Serial.println("react: triple-tap -> peekaboo");
}

void onLongPress(uint32_t now) {                         // a hug
  react(HUGGED, COUNT_OF(HUGGED), 2500, "long press (hug)");
  affection = fminf(100, affection + 0.5f);
  petCount = 0;
}

// called from the main loop: second half of peekaboo
void interactTick(uint32_t now) {
  if (peekabooAt && now >= peekabooAt) {
    peekabooAt = 0;
    playReaction(random(2) ? E_SURPRISED : E_LAUGH, 1500);
  }
}
