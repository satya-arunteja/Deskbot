# Deskbot — Strategy & Roadmap

Last updated: 2026-12-21
Repo: github.com/satya-arunteja/Deskbot (private)

## Hardware (V1)
- ESP32 classic (ESP32-D0WD-V3, WROOM, no PSRAM), board setting: ESP32-WROOM-DA Module
- Waveshare 1.54" OLED, SSD1309, 128x64, 4-wire SPI
- Wiring: CLK 18, DIN 23, CS 5, DC 19, RST 21, VCC 3V3, GND
- Power: USB-C 5 V / 1 A adapter. Updates over Wi-Fi (OTA, password protected)
- Input for now: BOOT button (GPIO 0) + Serial commands

## Product pillars (every feature must serve one)
1. Character — looks alive, readable at a glance
2. Responsiveness — every input gets an immediate, fitting reaction
3. Variety & growth — still surprising after week 6
4. Utility — clock, focus timer, timers
5. Reliability — offline-first, safe updates, no burn-in, never annoying

## Gap priority (decided)
1. OTA safety net (self-test + rollback) — every future change ships through OTA
2. Saved settings + central config (NVS) — foundation for memory, quiet hours, tunables
3. Anti-repetition (variants + randomness) — built into the expression data format
4. Anti-annoyance (quiet hours, cap on attention-seeking)
5. Memory & long-term growth
6. Games that create emotion (gloat / sulk / celebrate)

## Engineering rules (safe, debuggable, no burnout)
- Never mix a refactor with a feature in the same commit
- One new subsystem per milestone; every milestone ends in a working, committed state
- Every tunable lives in one config table: editable over Serial, saved in flash, later editable from a web page
- Always keep a USB recovery path; OTA must stay in every build
- Observability first: version on boot, `status` command (uptime, free memory, reset reason, Wi-Fi)
- Network work runs in a background task with timeouts; the face never waits on the network
- Offline-first: the bot is complete without Wi-Fi
- Fine-tuning comes later; ship the maximum agreed scope, then refine

## Milestones (V1, no new hardware)
| # | Version | Scope | Definition of done |
|---|---|---|---|
| M0 | v0.1 | Foundation: display, OTA, Git, intro, 5 moods, attention + clock (step 2a) | 2a tested and committed |
| M1a | v0.2 | Split code into modules — no behaviour change | Bot behaves exactly as v0.1 |
| M1b | v0.3 | Config table (Serial `get`/`set`, saved in NVS), version + `status`, OTA self-test + rollback, 1.9 MB partitions | Settings survive reboot; a deliberately broken update rolls back by itself |
| M2 | v0.4 | Expression library: 40 expressions as data, 2–4 variants each, randomised timing/size, animation principles, idle "life" library | No two consecutive reactions identical; browsable with `expr` |
| M3 | v0.5 | Behaviour brain: needs → moods, personality, memory of what you react to, welcome-back, time-of-day greetings, unlocks over days, quiet hours, attention cap | Day 1 vs day 7 behaviour differs; silent in quiet hours |
| M4 | v0.6 | Interaction vocabulary: tap / double / long / rapid pokes, reaction tables, escalation (annoyed / affection), easter eggs | ≥3 reactions per gesture |
| M5 | v0.7 | Activities: focus timer + timers, self-playing Snake & Brick Breaker with emotional reactions | Bot reacts to its own wins/losses; works offline |
| M6 | v1.0 | Polish: burn-in/night tuning, Wi-Fi setup page (no hard-coded passwords), 24 h soak test, README + demo GIF | 24 h no crash/leak; setup without editing code |

Later — V2: IMU + Edge Impulse gestures, touch, servo hands/ears, buzzer sound, ESP-NOW link, laptop link. V3: cloud AI, voice (likely ESP32-S3 + PSRAM).

## Internet features backlog (pick after approval)
- In use now: internet time (NTP, IST), OTA over local Wi-Fi
- Weather & sunrise/sunset (Open-Meteo, no API key, non-commercial) → mood/expressions, automatic night timing
- GitHub activity check (public API, 60 requests/hour unauthenticated) → celebrate commits / streak
- Indian festivals & holidays → special expressions on those days
- Phone control page hosted by the bot (settings, moods, messages)
- Auto-update from GitHub Releases (content packs)
- Air quality (Open-Meteo air-quality API)
- Later: cloud AI replies

## Decisions log
- Own face engine on U8g2 (no GPL library code); hybrid expressions (procedural eyes + small icons)
- Moods: happy, sad, sleepy, angry, bored (+ neutral resting face)
- Games: self-playing Nokia-style Snake + Brick Breaker
- Focus timer default 25 / 5 min
- V1 expression target: 40 (refine later)
- Quiet hours = night window 23:00–07:00, as an editable config value
- Partition scheme: Minimal SPIFFS (1.9 MB APP with OTA)
- Repo private until polished; secrets.h never committed

## Process per milestone
Spec in chat → Satya approves → build → test checklist on the bot → commit → tag → CHANGELOG line → decision log update.

## Evidence summary (Dec 2026 research)
- Repetition is the main long-term complaint (Eilik, EMO owner reviews); variety must be engineered
- Responsiveness and many reaction triggers matter more than an "AI" label
- Cozmo: film-animation pipeline; reactions combine differently each time; failure shown as emotion
- Bond grows over time (emotion engine, repeating what the owner cheered for)
- Seasonal firmware updates keep products fresh → OTA as content channel
- Offline behaviour matters; Wi-Fi setup is a top complaint for connected robots
- Espressif OTA docs: app self-test, then mark valid or roll back
- Note: several owner-experience articles come from companion-robot vendor blogs; treated as indicative
