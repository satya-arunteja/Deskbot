# Deskbot

A small desk companion on an ESP32 and a 1.54-inch OLED. It has moods and 40 expressions, reacts to a
single button, follows the weather and the shape of your day, has a cat that visits, and is controlled
from your phone over Wi-Fi — no app, no cloud account, everything written from scratch.

![Deskbot working on its laptop, Chinnu jumping, a shooting star, a coffee break, playtime](docs/media/hero.gif)

<sub>Rendered from the firmware's own drawing code by a PC simulator (see [How it's tested](#how-its-tested)).
Photos of the real bot will follow.</sub>

---

## Why it exists

> "I have a feeling I want a desk bot to be a companion — it will be by my side."

That was the whole brief. Small desk robots that show a face on a screen exist as products; Deskbot
is not a copy of any of them. It is its own code, built up one feature at a time, each one added because
something came up while living with it. Three rules came from the start and never changed:

- **Inspired, not copied.** "We will add our mark."
- **Free and open only.** "Everything should be open source — or we take the idea of a paid service and create our own."
- **Feeling over action.** "No need to get that action clear, but that feeling." Motion has to be "smooth, not clumsy."

The rest of this page is the story of what got built, why, and what went wrong on the way.

---

## What it does

| | What you see | Why it's there | Since |
|---|---|---|---|
| **Face** | 40 expressions from procedurally drawn eyes, with variants, blinks, idle life and a slow drift that protects the OLED | A face has to look alive and be readable at a glance | v0.4 |
| **Moods and memory** | Needs turn into moods (happy, sad, sleepy, angry, bored); it remembers which reactions you liked, greets you, counts days together, keeps quiet hours | So it isn't the same bot on day 7 as on day 1 | v0.5 |
| **One-button language** | Tap, double, triple, long press, hold, rapid pokes — each with several reactions and escalation | The only input on the board is the BOOT button | v0.6 |
| **Focus, timers, games** | 25/5 focus timer, countdown timer, and self-playing Snake and Brick Breaker that it cheers or sulks at | Something useful to do together, with feelings attached | v0.7 |
| **Phone page** | Scan a QR on the bot: moods, expressions, messages, games with take-control, settings with Save/Cancel/Reset, rename | To control everything built so far, from the phone on the same Wi-Fi, with no app | v1.2 |
| **Acts** | Short scenes: a headset music act, bedtime and afternoon naps in line art, mouth moments | Moments with depth, not just faces | v1.1–1.3 |
| **Sky** | Clouds in three depths, sun peeking out, storm flashes, shooting stars — picked from the real weather | It already knew the weather; now it looks up at it | v1.5 |
| **Your mood** | Tell it you're busy, tired, happy or low: it works on its own laptop next to you, has a coffee, plays more or stays gentle | "If I'm busy it should show some laptop or PC typing" | v1.6 |
| **Learns your day** | Learns when you usually arrive and when you're last around at night; bedtime follows you; dozes in hours you're usually away | A companion should know your routine — offline, on the bot only | v1.7 |
| **Chinnu** | A small cat that visits a few times a day: sits, naps, plays, jumps at the face or walks off; tap to pet | "Small and recognizable." Its visits follow your mood | v1.8 |
| **Weather you can see** | A weather screen (now, high/low, rain chance, next 12 hours), a morning heads-up and a "rain soon" warning | "I noticed our bot reading the weather, but won't it show for me? Or on display?" | v1.8.1 |

<p>
<img src="docs/media/work.gif" width="32%" alt="Working on its laptop, front and side view">
<img src="docs/media/chinnu.gif" width="32%" alt="Chinnu visiting">
<img src="docs/media/coffee.gif" width="32%" alt="Coffee when you're tired">
</p>
<p>
<img src="docs/media/sky.gif" width="32%" alt="Sky act">
<img src="docs/media/bedtime.gif" width="32%" alt="Bedtime">
<img src="docs/media/mouth-moments.gif" width="32%" alt="Mouth moments">
</p>

**The phone page** is a single web page served by the bot itself. It shows the bot's real screen live,
keeps notes of what looks off, has four looks, a 24-hour timeline for bedtime/naps/quiet hours, quick
messages, a weather card and what the bot has learned about your day.

<p>
<img src="docs/media/phone-looks.png" width="64%" alt="The phone page in its four looks">
<img src="docs/media/phone-weather-card.png" width="30%" alt="Phone weather card">
</p>

---

## How it grew

Every version below was a conversation: something felt missing or wrong, it got discussed, built,
looked at, and changed again. The full list is in [CHANGELOG.md](CHANGELOG.md).

**Foundation (v0.2 – v1.0).** Before any new feature, the single sketch was split into modules, then
given a config table saved in flash, a `status` report, and OTA updates that test themselves and roll
back if the new firmware doesn't come up. Only then came the 40-expression library, the behaviour
brain, the one-button vocabulary, the games and timers, and a Wi-Fi setup page so Wi-Fi can be set
without editing code.

**Giving it moments (v1.1 – v1.3).** A face alone gets repetitive, so an *act engine* was added: short
timed scenes with their own drawing. The music act came first — a headset from a hidden corner, ear cups bigger
"by 1.25 when on head, and keep that." The hand went through a few shapes; a paw was rejected
("not good at all") in favour of a soft mitten. A bed act followed, redrawn as line art after the first
version didn't feel right, with a moon and stars at night.

**Control from the phone (v1.2, v1.6).** The bot serves its own page — QR code, PIN, JSON over plain
HTTP, nothing to install. It later grew a live view of the bot's screen (1 KB per frame), notes,
`deskbot.local`, and a home-screen icon, after "do all in this version."

**A restart loop (v1.4.1 → v1.4.3).** After a network feature was added, the bot started "restarting a lot
and saying hi and restarting again." The serial log showed the task watchdog firing on core 0. The cause:
the HTTPS read in the core library waits in a loop without pausing for up to its timeout, starving the
idle task. The fix was HTTP/1.0 with 3-second waits, the network tasks at the lowest priority, and a pause
inside the JSON reader — plus a crash guard that switches to a safe mode after three crashes in a row,
so one bad update can't keep the bot stuck in a loop. (That feature, a Spotify "now playing" trigger,
was later switched off by choice; the code is kept.)

**Feeling, not just action (v1.5 – v1.6).** The sky act brought rain with an umbrella. It was rejected:
"it feels no depth… I need to feel that expression." The rain rework is parked until the rainy season,
with a clear direction — the bot suffering in heavy rain, enjoying light rain, depending on its mood.
The mood scenes came from the same idea: when you're busy it works next to you, peeking over its own
laptop or turned sideways to it; when you're tired it has a coffee, nods off, blows on the cup and perks up.

**Learning your day (v1.7).** The bot can only notice when you touch it or use the phone, so that's what
it learns from: which hours you're around, when you arrive, when you're last around at night — separately
for weekdays and weekends. Tested by simulating 21 days minute by minute. The first run mixed weekday and
weekend nights into one bedtime; the simulation caught it.

**A bug the tests missed (v1.8.1).** v1.7.0 shipped with the learning code never called from the main
loop — the simulation called it directly, so it passed. Found while wiring the next feature. The build
now warns about any `*Tick()` or `*Begin()` function that nothing calls.

**Chinnu and the weather (v1.8 – v1.8.1).** A cat, "small and recognizable," drawn from simple shapes
so it can walk, sit, curl up and pounce. Its name shows only on the first visit of the day, and the kind
of visit follows your mood. The weather finally became visible — on the bot, on the phone, and as a
heads-up when rain is coming.

**Tried and set aside.** A full body that walks to bed was sketched with size limits worked out
(at most ~56 px tall, 2 px outlines), then parked — "use the processor and space for other features."

---

## Engineering notes

Decisions that shape the code, and what they cost:

- **Own face engine on U8g2.** No GPL code, full control over motion. U8g2 takes unsigned coordinates,
  so shapes that slide off the screen go through small clipped helpers (`clipSpan`, `fillDisc`, …).
- **Offline first.** Network work runs in background tasks with timeouts; the face never waits for the
  network. Without Wi-Fi the bot is complete except weather, time and the phone page.
- **Safe updates.** OTA with self-test and rollback; a crash guard kept in RTC memory counts crashes
  across restarts and starts a safe mode after three.
- **One config table.** Every setting lives in one place — editable over Serial, saved in flash (NVS),
  shown on the phone with Save/Cancel.
- **One HTTPS job at a time.** A mutex keeps weather and other HTTPS jobs from connecting together
  (~40–50 KB RAM each while connected).
- **Space budget.** Firmware uses 71% of the 1.9 MB app slot and 22% of RAM. The rule is to stay under
  80%, keeping room for sensors and on-device learning later.
- **Privacy by default.** What it learns about your day stays on the bot and can be wiped from the phone.
  Wi-Fi, OTA and location settings live only in `secrets.h`, which is never committed.

---

## How it's tested

The bot runs on hardware, but most of the checking happens on a PC first:

- **Screen simulator.** The real drawing and behaviour code is compiled for the PC against small stand-ins
  for the Arduino libraries. It writes every frame of the 128×64 screen to a file, which becomes the GIFs
  on this page. Layout bugs (a lid hiding the eyes, text running off the edge) are fixed here.
- **Phone page.** Tested in a headless phone-sized browser against a mock bot that serves real JSON from
  the simulator.
- **Long-running behaviour.** Routine learning was checked by simulating three weeks of a made-up routine.
- **Network parsing.** The weather reader is tested on a sample answer in the provider's format.
- **Build guard.** The build warns if a module's tick or setup function is never called.

**Status:** versions up to v1.4.1 have run on the real bot. Later versions are built and
simulator-tested; on-device testing is in progress.

---

## Hardware

| Part | Details |
|---|---|
| Board | ESP32 (ESP32-D0WD-V3, WROOM module, no PSRAM) |
| Display | Waveshare 1.54" OLED, SSD1309, 128×64, 4-wire SPI |
| Wiring | CLK 18 · DIN 23 · CS 5 · DC 19 · RST 21 · VCC 3V3 · GND |
| Input | The board's BOOT button (GPIO 0) |
| Power | USB-C, 5 V |

Next hardware candidates: a copper-tape touch pad, light sensor, microphone, motion sensor, servos for
hands and ears.

---

## Code map

| Area | Files |
|---|---|
| Face and drawing | `face.cpp` (expressions, eyes, motion), `gfx.cpp`, `mouth.cpp`, `scenes.cpp`, `clockface.cpp` |
| Behaviour | `brain.cpp` (needs → mood, memory), `interact.cpp`, `input.cpp` (button + Serial commands) |
| Acts | `acts.cpp` (engine + music), `bed.cpp`, `sky.cpp`, `moodacts.cpp` (work, coffee), `cat.cpp` (Chinnu) |
| You | `you.cpp` (your mood), `routine.cpp` (learns your day) |
| Activities | `activities.cpp` (menu, focus, timer, stats), `games.cpp` (Snake, Brick Breaker) |
| Network | `net.cpp` (Wi-Fi, OTA, time), `wifisetup.cpp`, `weather.cpp`, `wxcard.cpp`, `phone.cpp`, `phoneui.cpp`, `phonepage.h` |
| System | `system.cpp` (status, crash guard), `settings.cpp` (config table), `deskbot.h` |

---

## What's next

- Chinnu, step 2: needs, and Feed / Play / Pet from the phone (the bot stays the main character)
- The rain rework, when the rainy season comes
- Scenes for the "happy" and "low" moods
- Touch pad and light sensor

---

## Credits

- Display library: [U8g2](https://github.com/olikraus/u8g2) by olikraus (BSD-2-Clause)
- Board support: [Arduino core for the ESP32](https://github.com/espressif/arduino-esp32) by Espressif
- Weather data by [Open-Meteo.com](https://open-meteo.com/) (CC BY 4.0)

## License

To be decided.
