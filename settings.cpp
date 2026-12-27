// settings.cpp - one table of every tunable value.
// Change any value over Serial:  config | get <key> | set <key> <value> | config reset
// Values are saved in flash (NVS) and survive reboots and updates.
#include "deskbot.h"
#include <Preferences.h>

Config cfg;
static Preferences prefs;

struct Setting {
  const char* key;      // max 15 characters (NVS limit)
  int32_t*    val;
  int32_t     def, lo, hi;
  const char* help;
};

static const Setting SETTINGS[] = {
  // attention + clock
  { "idle_s",       &cfg.idle_s,       60,   10, 3600, "seconds untouched before calm/dim" },
  { "clock_s",      &cfg.clock_s,     300,   30, 7200, "seconds untouched before clock view" },
  { "peek_s",       &cfg.peek_s,       45,   10,  600, "idle: peek at the time every N s" },
  { "clock_24h",    &cfg.clock_24h,     0,    0,    1, "1 = 24-hour clock" },
  { "chime",        &cfg.chime,         1,    0,    1, "1 = hourly chime" },
  { "night_on",     &cfg.night_on,     23,    0,   23, "night mode starts (hour)" },
  { "night_off",    &cfg.night_off,     7,    0,   23, "night mode ends (hour)" },
  { "quiet_on",     &cfg.quiet_on,     23,    0,   23, "quiet hours start (hour)" },
  { "quiet_off",    &cfg.quiet_off,     7,    0,   23, "quiet hours end (hour)" },
  // brightness (OLED contrast 1-255)
  { "bright",       &cfg.bright,      255,    1,  255, "active brightness" },
  { "bright_idle",  &cfg.bright_idle, 110,    1,  255, "idle brightness" },
  { "bright_clock", &cfg.bright_clock, 45,    1,  255, "clock-mode brightness" },
  { "bright_night", &cfg.bright_night,  6,    1,  255, "night brightness" },
  // behaviour
  { "hi_intro",     &cfg.hi_intro,      1,    0,    1, "1 = paw waves Hi at power-on" },
  { "fps",          &cfg.fps,          30,   10,   60, "animation frames per second" },
  { "greet",        &cfg.greet,         1,    0,    1, "1 = morning / welcome-back greetings" },
  { "welcome_h",    &cfg.welcome_h,     2,    1,   24, "hours away before a welcome-back" },
  { "seek_cap",     &cfg.seek_cap,      2,    0,    6, "max attention-seeking per hour (0 = never)" },
  // activities
  { "focus_min",    &cfg.focus_min,    25,    1,   90, "focus session length (min)" },
  { "break_min",    &cfg.break_min,     5,    1,   30, "break length (min)" },
  { "self_play",    &cfg.self_play,     1,    0,    1, "1 = plays a game by itself when bored" },
  { "weather",      &cfg.weather,       1,    0,    1, "1 = weather reactions (needs location in secrets.h)" },
  { "weather_min",  &cfg.weather_min,  30,   10,  180, "minutes between weather updates" },
  // acts (animated stories)
  { "acts",         &cfg.acts,          1,    0,    1, "1 = bot plays acts by itself (music...)" },
  { "music_s",      &cfg.music_s,      30,    5,  300, "seconds of listening in the music act" },
  { "music_ph",     &cfg.music_ph,      1,    0,    6, "music acts per hour (normal hours)" },
  { "busy_ph",      &cfg.busy_ph,       2,    0,    6, "music acts per hour (busy slot + evening)" },
  { "busy_on",      &cfg.busy_on,      15,    0,   23, "busy slot starts (hour)" },
  { "busy_off",     &cfg.busy_off,     17,    0,   23, "busy slot ends (hour)" },
  // phone page
  { "phone_pin",    &cfg.phone_pin,     1,    0,    1, "1 = phone page needs the PIN shown on the bot" },
  // bed and naps
  { "bed_time",     &cfg.bed_time,   2230,    0, 2359, "bedtime as HHMM (2230 = 10:30 PM)" },
  { "bed_dark",     &cfg.bed_dark,     30,    0,  240, "minutes in bed before the screen turns off (0 = stays dim)" },
  { "nap_on",       &cfg.nap_on,       13,    0,   23, "afternoon nap window starts (hour)" },
  { "nap_off",      &cfg.nap_off,      15,    0,   23, "afternoon nap window ends (hour)" },
  { "nap_min",      &cfg.nap_min,       3,    1,   30, "nap length (minutes)" },
  // eyes
  { "curiosity",    &cfg.curiosity,     1,    0,    1, "1 = the outer eye grows when looking far to the side" },
  { "sky",          &cfg.sky,           1,    0,    1, "1 = sky act: looks up at the weather" },
  { "wx_tell",      &cfg.wx_tell,       1,    0,    1, "1 = shows the weather on your first morning greeting and when rain is coming" },
  { "cat",          &cfg.cat,           1,    0,    1, "1 = Chinnu the cat visits" },
  { "cat_pd",       &cfg.cat_pd,        3,    0,   10, "cat visits per day (08:00-22:00, 90 min apart)" },
  { "learn",        &cfg.learn,         1,    0,    1, "1 = learn your day (on the bot only)" },
  { "bed_auto",     &cfg.bed_auto,      1,    0,    1, "1 = bedtime follows when you're usually last around (within 90 min)" },
  { "learn_doze",   &cfg.learn_doze,    1,    0,    1, "1 = doze (dim) in hours you're usually away, after 15 min alone" },
  { "wk_sat",       &cfg.wk_sat,        1,    0,    1, "1 = Saturday counts as weekend" },
  { "work_side",    &cfg.work_side,    40,    0,  100, "% of work scenes seen from the side (rest: peeking over the laptop)" },
  { "work_focus",   &cfg.work_focus,   50,    0,  100, "% of Focus sessions shown as the bot working (rest: big timer)" },
  { "sky_ph",       &cfg.sky_ph,        1,    0,    4, "sky acts per hour (30 min apart; also when rain starts or stops)" },
  // Spotify (needs SPOTIFY_* in secrets.h)
  { "spotify",      &cfg.spotify,       1,    0,    1, "1 = headset on when your Spotify is playing" },
  { "sp_poll",      &cfg.sp_poll,       8,    5,   60, "seconds between Spotify checks" },
  { "sp_title",     &cfg.sp_title,      1,    0,    1, "1 = show the song title when it changes" },
};
static const int SETTING_COUNT = sizeof(SETTINGS) / sizeof(SETTINGS[0]);

static const Setting* findSetting(const char* key) {
  for (int i = 0; i < SETTING_COUNT; i++)
    if (!strcmp(SETTINGS[i].key, key)) return &SETTINGS[i];
  return nullptr;
}

void loadSettings() {
  prefs.begin("cfg", true);
  for (int i = 0; i < SETTING_COUNT; i++) {
    const Setting& s = SETTINGS[i];
    int32_t v = prefs.isKey(s.key) ? prefs.getInt(s.key, s.def) : s.def;
    *s.val = constrain(v, s.lo, s.hi);
  }
  prefs.end();
}

bool setSetting(const char* key, int32_t value) {
  const Setting* s = findSetting(key);
  if (!s) return false;
  *s->val = constrain(value, s->lo, s->hi);
  prefs.begin("cfg", false);
  prefs.putInt(s->key, *s->val);
  prefs.end();
  return true;
}

bool getSetting(const char* key, int32_t& out) {
  const Setting* s = findSetting(key);
  if (!s) return false;
  out = *s->val;
  return true;
}

void resetSettings() {
  prefs.begin("cfg", false);
  prefs.clear();
  prefs.end();
  loadSettings();
}

void printSettings() {
  Serial.println("settings (set <key> <value>):");
  for (int i = 0; i < SETTING_COUNT; i++) {
    const Setting& s = SETTINGS[i];
    Serial.printf("  %-13s = %-5ld (default %ld, %ld..%ld)  %s\n", s.key, (long)*s.val,
                  (long)s.def, (long)s.lo, (long)s.hi, s.help);
  }
}

// true if hour h is inside the window [on, off) - works across midnight
bool inHourWindow(int h, int on, int off) {
  if (on == off) return false;
  if (on < off) return h >= on && h < off;
  return h >= on || h < off;
}

// all settings for the phone page: [{"k":key,"v":value,"lo":min,"hi":max,"h":help}, ...]
void settingsJson(JBuf& j) {
  j.raw("[");
  for (int i = 0; i < SETTING_COUNT; i++) {
    const Setting& s = SETTINGS[i];
    j.sep(); j.raw("{");
    j.kv("k", s.key); j.kv("v", (long)*s.val); j.kv("lo", (long)s.lo); j.kv("hi", (long)s.hi); j.kv("h", s.help);
    j.raw("}");
  }
  j.raw("]");
}
