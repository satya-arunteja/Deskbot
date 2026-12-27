---
title: "Deskbot: A Small Companion on My Desk"
deck: "It started with one wish. It's not finished, and that's the fun part."
date: December 2026
read: 2 min
---

# Deskbot: A Small Companion on My Desk

*It started with one wish. It's not finished, and that's the fun part.*

![Deskbot working on its laptop, its cat Chinnu jumping, a shooting star, a coffee break](../media/hero.gif)

## Prologue

At 22:30, a small screen on my desk gets sleepy. It pulls up a blanket, and a moon comes out.

If I tell it I'm busy, it opens a laptop of its own and types next to me, glancing up at me now and
then. If I tell it I'm tired, it has a coffee: nods off, blows on the cup, sips, perks up. A cat called Chinnu drops by a few times
a day — sometimes to nap, sometimes just to walk past and ignore it.

None of this is a video. It's a 128×64 screen, one button, and code.

## Why I built it

> "I have a feeling I want a desk bot to be a companion — it will be by my side."

That was the whole idea. Desk robots with a face on a screen already exist; I wanted my own — inspired,
not copied. "We will add our mark."

The first rain animation had the bot holding an umbrella. It was clear what it was doing, but "it feels
no depth… I need to feel that expression. No need to get that action clear, but that feeling." The same
goes for every movement: "smooth, not clumsy."

## The tech, in one paragraph

Deskbot runs on a classic ESP32 driving a Waveshare 1.54-inch SSD1309 OLED (128×64, SPI), with the
board's BOOT button as its only input. The face is my own engine on top of the U8g2 library: 40
expressions drawn from simple shapes, not images, so they can blend and move. Wi-Fi work runs in
background tasks so the face never waits. The bot serves its own phone page (no app), reads free
weather from Open-Meteo, learns my daily routine offline and keeps it only on the bot, and updates
over Wi-Fi with a self-test that rolls back a bad update. Most changes are first checked in a PC
simulator that runs the real drawing code and records the screen.

## Where it is now

The bot is on version 1.8. Earlier versions have run on the real hardware; the newest ones are tested
in the simulator and going onto the bot next. On the list after that: a touch pad, a light sensor, and
Chinnu asking for food.

*The full story of every version, including what broke, is in the project's README.*
