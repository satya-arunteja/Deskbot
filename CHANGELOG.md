# Changelog

## v1.3.0 — Bed, naps, mouth moments, settings
- Bed act: a yawn, the hand pulls a bed out of the hidden corner, the face lies on the pillow, blanket, Zzz; a touch wakes it (blanket off, sit up, stretch). At night a single tap is only a sleepy peek
- Bedtime from `bed_time` (22:30) to `night_off`; screen off after `bed_dark` minutes; gets up by itself an hour after night_off if nobody touches it
- Afternoon nap (`nap_on`–`nap_off`, 13–15 h) when untouched 10 min and sleepy or bored, once a day, `nap_min` long
- Sleep button / 2.5 s hold now lies down in bed first, then the screen turns off
- Mouth moments: yawn (paw covers it), giggle, surprised (paws on cheeks), thinking (paw on chin), laugh, sad. The face lifts a little to make room; eyes unchanged
- Phone page: Nap and Bedtime buttons; settings wait for Save/Cancel (beside the title), changed rows are marked; Reset to defaults asks first; bedtime as a time picker
- Commands: `act nap`, `act bed`, `act wake`, `name <text>`, `name reset`
- Your bot's name is editable (phone: pencil next to the name; Serial: `name <text>`), up to 24 characters; kept in flash through updates and settings resets

## v1.2.0 — Phone page
- The bot serves its own control page on your Wi-Fi (no app, no internet): Menu → Phone shows a QR code, the address and a PIN
- Page: live mood face, needs, weather; quick actions (music, pet, hi, clock, wake/sleep); messages; moods; all 40 expressions; games with take-control (d-pad / swipe for Snake, slider for Bricks); focus and timer; every setting as a slider or switch
- Messages up to 80 characters, shown for 10 s, 30 s or until you tap; text size adapts to the length
- Your best game scores are kept separately from the bot's
- Commands: `phone`, `pin`, `phone newpin`, `msg <text>`, `msg off`. Setting: `phone_pin`

## v1.1.0 — Acts: music
- Act engine: step-by-step animated stories on the face, eyes that follow moving things, whole-face nod and sway, faster face changes during an act
- Music act: the hand fetches the headset from the hidden right corner, puts it on, the bot nods to the beat with notes, then puts it back
- Plays by itself in happy, neutral or bored moods; more often in the busy slot (15–17 h) and evenings, and in cloudy or rainy weather; never in quiet hours
- A touch during the act ends it politely. Settings: `acts`, `music_s`, `music_ph`, `busy_ph`, `busy_on`, `busy_off`. Commands: `act`, `act music`, `act stop`

## v1.0.0 — M6 Polish
- Wi-Fi setup from a phone: the bot opens "Deskbot-Setup" (password on screen), pick a network at 192.168.4.1; saved in flash. `wifi setup`, `wifi forget`, or Menu → Wi-Fi
- Burn-in protection: the face drifts 0–2 px every 2 minutes (the clock already shifted)
- Health: memory warning, slowest-loop time in `status`
- Faces tuned: proud, annoyed. Greeting paw no longer overlaps the eyes

## v0.7.0 — M5 Activities
- Menu on long-press: Focus, Timer, Snake, Bricks, Stats
- Focus timer (25/5 by default, `focus_min`, `break_min`), countdown timer with presets, stats screen
- Self-playing Snake and Brick Breaker; the bot gloats on a new best and sulks on a bad run; plays by itself when bored
- Weather + sunrise/sunset (Open-Meteo): weather moments, icon and temperature on the clock, morning starts at sunrise, calmer evenings

## v0.6.0 — M4 Interactions
- Gestures: tap, double, triple (peekaboo), long press, hold 2.5 s (sleep), rapid pokes
- Mood-aware reactions (3+ per mood), poke escalation to annoyed/furious with a grumpy cool-down, petting, easter eggs

## v0.5.0 — M3 Behaviour brain
- Needs (energy, social, fun) drive the mood; affection grows slowly
- Remembers which reactions you respond to and shows them more often
- Morning and welcome-back greetings, days together (unlocks), quiet hours, limited attention-seeking
- Saved in flash; `brain`, `brain reset`, `unlock all`

## v0.4.0 — M2 Expression library
- 40 expressions as data: 12 drawing styles, 16 effects, 7 motion styles
- Variants so the same reaction never repeats exactly; anticipation and follow-through
- Idle life (yawns, glances, winks, sighs); `expr list`, `expr <n|name>`, `expr all`

## v0.3.0 — M1b Platform
- One config table: `config`, `get`, `set`, `config reset` (saved in flash)
- `status` report, version on boot, OTA self-test with automatic rollback
- Partition scheme: Minimal SPIFFS (1.9 MB app with OTA)

## v0.2.0 — M1a Modules
- Firmware split into modules, no behaviour change

## v0.1 — Foundation
- Display, intro scenes, 5 moods, clock with auto-dimming, OTA, Git
