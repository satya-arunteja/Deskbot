# Changelog

## v1.8.1 - weather you can see; Chinnu follows your mood
- FIX: routine learning (v1.7.0) was never started in the main loop, so v1.7.0 learned nothing on the
  bot. Now running. The build script also warns if any *Tick / *Begin function is never called.
- Weather screen on the bot: big icon and temperature, feels-like, today's high/low, rain chance,
  humidity / sunrise-sunset (taking turns), and the next 12 hours every 2 hours (icon, temperature,
  rain chance). Opens from the menu ("Weather", after Timer), from the phone, or `weather show`.
  A tap closes it.
- The bot tells you by itself (`wx_tell`): after your first greeting of the morning (05:00-12:00) the
  weather screen slides in for 8 s; when rain is likely within the hour and it isn't raining yet, while
  you're around, it shows "Rain soon" with the time and chance (at most once every 3 hours).
- Weather fetch now also asks Open-Meteo (same free request) for feels-like, humidity, today's high/low
  and rain chance, and 12 hours ahead. Parsing moved to parseWeather() and tested on PC.
- Phone: Weather card with feels-like, humidity, high/low, rain today, sunrise/sunset, an hour-by-hour
  strip, a "Rain likely around ..." note, and "Show on the bot".
- Chinnu: its name shows only on the first visit of the day. Visits follow your mood: busy = quiet
  visits (nap, sit, snub), half as often; tired = mostly naps; happy = play and jump, 1.3x as often;
  low = sits close and naps, 1.5x as often.
- Menu order: Focus, Timer, Weather, Snake, Bricks, Stats, Phone, Wi-Fi, Back.

## v1.8.0 - Chinnu the cat visits
- Chinnu, a small cat (~22 px, drawn from simple shapes: pointed ears, round head, oval body, walking
  legs, a swaying tail), visits about `cat_pd` = 3 times a day (08:00-22:00, at least 90 min apart,
  only when the bot is idle). It walks in along the bottom, the bot notices it ("chinnu" shows above
  it), then one of: sit and groom / curl up and nap / play with the bot's hand and pounce /
  jump up at the face (fright, then giggles) / walk halfway, look, and walk off (the bot pouts).
  It leaves the other way and the bot waves.
- A tap during a visit pets Chinnu: love eyes, purring hearts, and it stays a little longer.
- Phone: "Chinnu" button under Quick; "Chinnu visiting" in the now-playing bar.
- Commands: `cat`, `cat sit|nap|play|jump|snub`, `cat name <name>` (saved; default "chinnu").
- Settings: `cat` (on/off), `cat_pd` (visits per day, 0-10).

## v1.7.0 - learns your day
- The bot learns your routine, offline and on the bot only, from when you touch it or use the phone
  page (it can't see you yet). Separately for weekdays and weekends:
  which hours you're usually around (fades over ~2 weeks), when you usually arrive (first touch after
  3+ hours away, from 05:00), and when you're usually last around at night (after 20:00).
- Bedtime follows you: usual last-around time + 15 min, rounded to 15 min, within 90 min of `bed_time`.
  Needs 5 weekday nights / 3 weekend nights; until then your setting is used (`bed_auto`).
- Near your usual arrival time it waits for you (looks around now and then); arriving within 20 min of
  it gets "On time!" instead of "Hey!".
- In hours you're usually away it dozes after 15 min alone: dim screen, dozing eyes (after 7 days;
  `learn_doze`). Saves the OLED too.
- Phone: "Your day" card with 24 hour bars, usual arrival, last-around and bedtime, and
  "Forget what it learned". Serial: `routine`, `routine reset`.
- New settings: `learn`, `bed_auto`, `learn_doze`, `wk_sat` (Saturday counts as weekend).
- Saved in flash (NVS "routine") once an hour and when the day turns over at 04:00.
- Breaks are not learned: without a sensor the bot can't tell when you step away from the desk.

## v1.6.1 - mood scenes
- You: busy -> the bot works on its own laptop next to you, in sessions of 3-6 min with 4-8 min of
  normal face between. Two views, picked per session (`work_side` = 40% side):
  front: peeks over the lid, eyes low and focused, both hands typing; side: turns to a laptop on its
  right, one hand on the keys, light from the screen. Typing comes in bursts, pauses and "thinking"
  stops; a small pill says what it's doing; every 1-2 min it glances up at you. Tap: it looks up and
  waves; tap again within 3 s: it wraps up. At the end it hops and throws confetti.
- Focus: each focus session is shown as the bot working (time left in the pill) or as the big timer
  (`work_focus` = 50%). A finished session ends with the hop and confetti, then the break.
- You: tired -> coffee: heavy eyes, nods off and jolts awake, brings a mug from the corner, blows on it,
  sips with eyes closed, perks up, sits content with steam rising. First one soon after you pick
  tired, then every 15-25 min. A tap: it finishes and puts the mug away.
- Commands: `act work [front|side]`, `act coffee`. Phone: "Now: Working" / "Now: Coffee".
- Mouth moments stay hidden during these scenes.

## v1.6.0 - phone page update
- Live screen: the page shows the bot's real screen, 5 times a second (`/api/screen`, 1 KB per frame).
  Turn it off with "Live screen"; it pauses by itself when the page is in the background.
- Note this: saves what the bot shows right now (screen picture, expression, act, mood, version) plus your
  words. Notes stay only on the phone; "Copy text" or "Download" (one HTML file with the pictures) to share.
- Also at http://deskbot.local (the name OTA already announces); shown on the QR screen too.
- Now playing: a bar under Quick shows the running act (e.g. "Sky - rain") with progress and Stop.
  Sky button: tap = from the weather, hold = pick a kind.
- You: tell the bot how you are (busy, tired, happy, low, normal) for 4 h. Busy/tired/low: fewer acts, no
  looking for you; happy: more acts and joyful moments; low: gentler moments. Command: `you <mood>`.
- Day: bedtime, night, quiet, nap and busy windows on one 24 h bar; drag the dots, Save like Settings.
- Messages: the last 5 sent and up to 8 kept quick messages (star), kept on the phone.
- Look: Cards, Pills, Calm or Glass, per phone.
- Add to Home screen: manifest and icon (`/manifest.json`, `/icon.png`, drawn by tools/make_icon.py).
  The bot serves plain http, so phones add a shortcut, not a full app.

## v1.5.0 - sky act
- New act: the bot looks up at the sky. The face shrinks a little and moves down, the sky lowers in,
  the eyes follow what moves, and the sky lifts away again (16-20 s). It uses the weather we already fetch:
  - clear: sun with turning rays; a cloud covers it (pout) and the sun peeks out again
  - cloudy: clouds at three depths (far = small and slow, near = big and fast); the sun or moon comes out
  - rain: rain falls on the face (blink, pout), the hand brings an umbrella, drops splash on it
  - storm: lightning flash, thunder shakes the face (shocked), then scared
  - fog: mist over the face (squint), the hand wipes it away
  - hot (35 C and up): big sun, heat shimmer, sweat drop, the hand fans the face
  - night (clear): moon, twinkling stars, shooting stars the eyes chase
- When: `sky_ph` times per hour (default 1, at least 30 min apart), and soon after the weather turns to rain
  or a storm, or the rain stops. A touch ends it early. Not at night, in quiet hours or while you're playing.
- New settings: `sky` (on/off), `sky_ph`. New command: `act sky [clear|cloudy|rain|storm|fog|hot|night]`.
- Phone page: "Sky" button under Quick.
- The short weather moments no longer start while an act is running.

## v1.4.4 — Menu fix
- Bug: in the menu, 2-3 quick taps opened the highlighted item, so tapping quickly toward "Phone" kept starting Focus/Timer/games
- Now every tap moves one item (5 quick taps = 5 items) and a long press chooses. "Back" or 15 s without input closes the menu
- Spotify can stay switched off: remove the SPOTIFY_* lines from secrets.h (or set `spotify` 0)

## v1.4.3 — Fix: restart loop with Spotify (task watchdog)
- Cause (from the Serial log): the Spotify job kept core 0 busy for over 5 s while waiting for an encrypted reply, so the task watchdog restarted the chip right after Wi-Fi connected
- Fix: plain HTTP/1.0 replies (no chunked reading, whose wait loop never pauses), at most 3 s per wait, Spotify and weather jobs at the lowest priority, a short pause after each block of the reply
- Includes the v1.4.2 crash guard (crash memory + safe mode)

## v1.4.2 — Crash guard
- Remembers what it was doing when a crash or power dip happened and prints it on the next boot
- After 3 crashes in a row it starts in SAFE MODE (weather, Spotify and the phone page off, "SAFE" in the corner) so it never loops; the next normal restart after 90 s of stable running clears it
- Spotify background job gets more memory (16 KB stack)

## v1.4.1 — Spotify, checked against Spotify's own review checklist
- Sign-in uses Authorization Code with PKCE: no client secret on the bot or in secrets.h (an older secret still works if present)
- Asks only for `user-read-currently-playing`
- 429 with QUOTA_EXCEEDED stops calls (no retry loop); other 429s wait for Retry-After
- 403 shows the likely cause (owner needs Premium / account not the app's user) and stops
- A refused sign-in stops and asks you to run the tool again; network/server errors back off 30 s -> 10 min
- Phone page credits the song "on Spotify" and shows Spotify problems
- `spotify now` retries after a stop

## v1.4.0 — Spotify, curiosity eyes, one-eye peek
- Spotify: when your Spotify plays (phone, laptop, anywhere), the bot fetches its headset and listens until you pause; the song title shows (and scrolls) when the track changes; a tap takes the headset off and snoozes it for 10 min. Podcasts count, ads don't. Titles in non-Latin scripts are hidden instead of shown as "?"; accents become plain letters
- One-time sign-in on a laptop: `tools/spotify_token.py` prints three lines for secrets.h. The newer token Spotify sends back is kept in flash
- Settings: `spotify`, `sp_poll` (8 s), `sp_title`. Commands: `spotify`, `spotify now`
- Phone page shows the playing song
- Curiosity eyes: looking far to one side makes the outer eye taller (setting `curiosity`)
- One-eye peek: at night in bed a tap opens just one eye; command `peek`
- Weather and Spotify take turns on the internet connection (keeps memory low)

## v1.3.1 — Bed redesign, night brightness fix
- Bed redrawn as line art (your reference): outlined posts, mattress and pillow, the bot's own rounded face outline shrinks with it onto the pillow, blanket with a soft rise over the body and a fold line, hand resting on the blanket, floor line
- Bedtime and Sleep at night show a crescent moon and twinkling stars; naps (daytime) don't
- Fix: after 23:00 everything was drawn at night brightness (6/255), so Sleep/Bedtime from the phone looked like nothing happened. Getting into bed and waking up now play at normal brightness; it dims only once asleep
- Fix: at night, anything you do (button or phone) is shown readable for 20 s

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
