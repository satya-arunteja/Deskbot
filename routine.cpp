// routine.cpp - the bot learns your day, offline, on the bot only.
//
// What it can notice: when you touch it or use the phone page (it has no sensor that sees you yet).
// From that it learns, separately for weekdays and weekends:
//   - which hours you're usually around  (24 bars, each 0-100%, older days fade: ~2 weeks of memory)
//   - when you usually arrive            (first touch of the day after 3+ hours away, from 05:00)
//   - when you're usually last around at night (last touch after 20:00) -> a learned bedtime
// What it does with it:
//   - bedtime follows you: last-around time + 15 min, within 90 min of the bed_time setting,
//     learned separately for weekdays (after 5 nights) and weekends (after 3)   (setting bed_auto)
//   - near your usual arrival time it waits for you: looks around now and then;
//     arriving within 20 min of it gets an "On time!"
//   - in hours you're usually away it dozes after 15 min alone: dimmer screen, calm eyes
//     (after 7 days of data)                                             (setting learn_doze)
// Saved in flash (NVS "routine") once an hour and when the day turns over (04:00).
// Nothing leaves the bot except to your own phone page. Forget it all: "routine reset" or the phone.
// Commands: routine, routine reset
#include "deskbot.h"
#include <Preferences.h>

static const uint32_t MAGIC = 0x52544E32;            // "RTN2"
struct RoutineData {
  uint32_t magic;
  uint8_t hist[2][24];                               // [weekday/weekend][hour]: how often you're around, 0-100
  int16_t arrive[2]; uint8_t arriveN[2];             // usual arrival, minutes after midnight
  int16_t last[2]; uint8_t lastN[2];                 // usual last-around at night, minutes after NOON (handles past midnight)
  uint16_t days;                                     // days learned
  uint32_t dayKey;                                   // the "day" being collected (starts 04:00), yyyymmdd
  uint32_t lastAct;                                  // epoch of the last thing you did (survives restarts)
  uint32_t todayHours;                               // bit per hour you were around today
  int16_t todayLast;                                 // today's last-around (minutes after noon), -1 = none
  uint8_t todayArrived, todayWeekend;
};
static RoutineData R;
static Preferences rp;
static uint32_t seenInteraction = 0, nextSave = 0, nextLook = 0;
static bool dirty = false, dozing = false;

static void clearAll() {
  memset(&R, 0, sizeof(R));
  R.magic = MAGIC; R.todayLast = -1;
  for (int k = 0; k < 2; k++) { R.arrive[k] = -1; R.last[k] = -1; }
}

static void save() {
  if (!dirty) return;
  rp.begin("routine", false); rp.putBytes("d", &R, sizeof(R)); rp.end();
  dirty = false;
}

void routineBegin() {
  rp.begin("routine", true);
  size_t n = rp.getBytes("d", &R, sizeof(R));
  rp.end();
  if (n != sizeof(R) || R.magic != MAGIC) clearAll();
  Serial.printf("routine: %u days learned\n", R.days);
}

void routineReset() {
  clearAll(); dirty = true; save();
  Serial.println("routine: forgotten");
}

static bool weekendDay(const struct tm& ti) {
  return ti.tm_wday == 0 || (ti.tm_wday == 6 && cfg.wk_sat);
}
// the bot's "day" runs 04:00 to 04:00, so a late night belongs to the evening before
static uint32_t routineDayKey(time_t t) {
  t -= 4 * 3600;
  struct tm ti; localtime_r(&t, &ti);
  return (ti.tm_year + 1900) * 10000UL + (ti.tm_mon + 1) * 100UL + ti.tm_mday;
}
static int ema(int old, uint8_t n, int sample) {     // first samples count more, then 25 %
  if (n == 0 || old < 0) return sample;
  float a = n < 4 ? 1.0f / (n + 1) : 0.25f;
  return (int)lroundf(old + a * (sample - old));
}

// close the finished day: fade the bars, add today; learn tonight's last-around time
static void closeDay() {
  if (R.dayKey == 0) return;
  int k = R.todayWeekend ? 1 : 0;
  for (int h = 0; h < 24; h++) {
    bool was = R.todayHours >> h & 1;
    R.hist[k][h] = (uint8_t)lroundf(R.hist[k][h] * 0.85f + (was ? 15 : 0));
  }
  if (R.todayLast >= 8 * 60) {                       // last around after 20:00
    R.last[k] = ema(R.last[k], R.lastN[k], R.todayLast);
    if (R.lastN[k] < 255) R.lastN[k]++;
  }
  if (R.todayHours && R.days < 65535) R.days++;
  Serial.printf("routine: day closed (%s), %u days learned\n", k ? "weekend" : "weekday", R.days);
}

static void startDay(time_t t) {
  struct tm ti; time_t s = t - 4 * 3600; localtime_r(&s, &ti);
  R.dayKey = routineDayKey(t);
  R.todayHours = 0; R.todayLast = -1; R.todayArrived = 0;
  R.todayWeekend = weekendDay(ti);
  dirty = true;
}

// you did something just now
static void onActivity(time_t t) {
  struct tm ti; localtime_r(&t, &ti);
  int mins = ti.tm_hour * 60 + ti.tm_min;
  R.todayHours |= 1UL << ti.tm_hour;
  int afterNoon = (mins - 12 * 60 + 1440) % 1440;
  if (afterNoon >= 8 * 60 || R.todayLast < 0 || afterNoon > R.todayLast) R.todayLast = afterNoon;
  int k = R.todayWeekend ? 1 : 0;
  bool longGap = R.lastAct && (uint32_t)t - R.lastAct >= 3 * 3600UL;
  if (!R.todayArrived && mins >= 5 * 60 && mins < 20 * 60 && longGap) {
    R.arrive[k] = ema(R.arrive[k], R.arriveN[k], mins);
    if (R.arriveN[k] < 255) R.arriveN[k]++;
    R.todayArrived = 1;
    Serial.printf("routine: you arrived %02d:%02d (usual %02d:%02d)\n", mins / 60, mins % 60, R.arrive[k] / 60, R.arrive[k] % 60);
  } else if (!R.todayArrived && mins >= 5 * 60) {
    R.todayArrived = 1;                              // already here: not an arrival
  }
  R.lastAct = (uint32_t)t;
  dirty = true;
}

// ---------------- What the rest of the bot asks ----------------
static int todayKind() { struct tm ti; if (!nowTm(ti)) return 0; time_t t = time(nullptr) - 4 * 3600; localtime_r(&t, &ti); return weekendDay(ti) ? 1 : 0; }

static int todayKind();
int routineBedtimeKind(int k) {                       // HHMM of the learned bedtime for weekdays (0) / weekends (1), or -1
  if (R.lastN[k] < (k ? 3 : 5) || R.last[k] < 0) return -1;
  int m = (R.last[k] + 15 + 12 * 60) % 1440;         // after noon -> clock minutes, +15 min
  m = (m + 7) / 15 * 15 % 1440;                      // round to 15 min
  int want = (cfg.bed_time / 100) * 60 + cfg.bed_time % 100;
  int d = ((m - want + 720 + 1440) % 1440) - 720;    // signed difference, -720..720
  d = constrain(d, -90, 90);                         // stay within 90 min of the setting
  m = (want + d + 1440) % 1440;
  return (m / 60) * 100 + m % 60;
}
int routineBedtimeHM() { return routineBedtimeKind(todayKind()); }
int bedTimeHM() {                                     // what the bed act uses
  int l = cfg.learn && cfg.bed_auto ? routineBedtimeHM() : -1;
  return l >= 0 ? l : cfg.bed_time;
}

static int usualArrive(int k) { return R.arriveN[k] >= 4 ? R.arrive[k] : -1; }

bool routineOnTime(uint32_t /*now*/) {
  struct tm ti; if (!cfg.learn || !nowTm(ti)) return false;
  int a = usualArrive(todayKind());
  int m = ti.tm_hour * 60 + ti.tm_min;
  return a >= 0 && abs(m - a) <= 20;
}

static bool expecting(const struct tm& ti) {
  int a = usualArrive(todayKind());
  int m = ti.tm_hour * 60 + ti.tm_min;
  return a >= 0 && !R.todayArrived && m >= a - 20 && m <= a + 45;
}

bool routineDozing() { return dozing; }

// ---------------- Every loop ----------------
void routineTick(uint32_t now) {
  if (!cfg.learn) { dozing = false; return; }
  struct tm ti;
  if (!nowTm(ti)) return;
  time_t t = time(nullptr);
  uint32_t dk = routineDayKey(t);
  if (dk != R.dayKey) { closeDay(); startDay(t); save(); }
  static bool first = true;
  if (first) { first = false; seenInteraction = lastInteraction; }   // a restart is not you
  if (lastInteraction != seenInteraction) {           // something you did (touch, phone)
    seenInteraction = lastInteraction;
    if (lastInteraction) onActivity(t - (time_t)((now - lastInteraction) / 1000));
  }
  if (now >= nextSave) { nextSave = now + 3600000UL; save(); }

  // waiting for you near your usual arrival time: look around now and then
  if (expecting(ti) && scene == SC_FACE && mode == MODE_FACE && !actRunning() && !asleep &&
      now >= reactionUntil && now >= nextLook) {
    nextLook = now + (uint32_t)random(60000, 150000);
    playReaction(random(3) ? E_CURIOUS : E_LONELY, 2200);   // "where are you?"
  }

  // usually-away hours: doze after 15 min alone
  int k = todayKind();
  bool away = R.days >= 7 && R.hist[k][ti.tm_hour] < 15;
  dozing = cfg.learn_doze && away && attention != AT_NIGHT && !actRunning() &&
           now - lastInteraction > 15UL * 60000UL && mode == MODE_FACE;
}

// ---------------- Telling you what it learned ----------------
static void hm(char* b, size_t n, int m) { if (m < 0) snprintf(b, n, "-"); else snprintf(b, n, "%02d:%02d", (m / 60) % 24, m % 60); }

void routinePrint() {
  Serial.printf("routine: %u days learned%s, bedtime now %04d\n", R.days, dozing ? ", dozing" : "", bedTimeHM());
  for (int k = 0; k < 2; k++) {
    char a[8], l[8], b[8];
    hm(a, 8, usualArrive(k));
    hm(l, 8, R.lastN[k] ? (R.last[k] + 12 * 60) % 1440 : -1);
    int bt = routineBedtimeKind(k); hm(b, 8, bt < 0 ? -1 : (bt / 100) * 60 + bt % 100);
    Serial.printf("  %s: arrive %s (%u days), last around %s (%u nights), learned bedtime %s\n",
                  k ? "weekends" : "weekdays", a, R.arriveN[k], l, R.lastN[k], b);
  }
  for (int k = 0; k < 2; k++) {
    Serial.print(k ? "  weekend " : "  weekday ");
    char bars[25];
    for (int h = 0; h < 24; h++) bars[h] = " .:-=+*#%@"[min(9, R.hist[k][h] / 10)];
    bars[24] = 0; Serial.print(bars);
    Serial.println();
  }
}

void routineJson(JBuf& j) {
  j.key("routine"); j.raw("{");
  j.kv("days", (long)R.days);
  j.kv("arrive0", (long)usualArrive(0)); j.kv("arrive1", (long)usualArrive(1));
  j.kv("arriveN0", (long)R.arriveN[0]); j.kv("arriveN1", (long)R.arriveN[1]);
  for (int k = 0; k < 2; k++) {
    j.kv(k ? "last1" : "last0", (long)(R.lastN[k] ? (R.last[k] + 12 * 60) % 1440 : -1));
    j.kv(k ? "lastN1" : "lastN0", (long)R.lastN[k]);
    j.kv(k ? "bed1" : "bed0", (long)routineBedtimeKind(k));
  }
  j.kv("bedUsed", (long)bedTimeHM()); j.kv("bedSet", (long)cfg.bed_time);
  j.kv("today", (long)todayKind()); j.kb("doze", dozing);
  for (int k = 0; k < 2; k++) {
    j.key(k ? "h1" : "h0"); j.raw("[");
    for (int h = 0; h < 24; h++) { j.sep(); j.num(R.hist[k][h]); }
    j.raw("]");
  }
  j.raw("}");
}
