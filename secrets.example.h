#pragma once
// Copy this file to secrets.h and fill in your own values.
// secrets.h is ignored by Git - never commit real passwords or your location.

// Wi-Fi (optional since v1.0: you can also set Wi-Fi from your phone with "wifi setup")
#define WIFI1_SSID   "your-wifi-name"
#define WIFI1_PASS   "your-wifi-password"
#define WIFI2_SSID   ""
#define WIFI2_PASS   ""

// Password the Arduino IDE asks for before a wireless (OTA) upload
#define OTA_PASSWORD "choose-a-password"
#define HOSTNAME     "deskbot"

// Weather (optional). Rounded coordinates, e.g. 1 decimal place. Leave "" to switch weather off.
#define WEATHER_LAT  ""
#define WEATHER_LON  ""

// Spotify (optional, needs Spotify Premium). Run tools/spotify_token.py once on your laptop;
// it prints these two lines (no client secret needed). Leave "" to switch Spotify off.
#define SPOTIFY_CLIENT_ID      ""
#define SPOTIFY_REFRESH_TOKEN  ""
