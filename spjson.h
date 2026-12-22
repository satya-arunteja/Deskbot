// spjson.h - tiny streaming JSON reader for Spotify's "currently playing" reply.
// Reads one character at a time (no big buffer) and keeps only what the bot needs.
// Plain C++ so it can be tested on a PC.
#pragma once
#include <stdint.h>
#include <string.h>

struct SpParsed {
  bool playing = false, gotPlaying = false;
  char type[12] = "";                 // track / episode / ad / unknown
  char title[48] = "";
  char artist[32] = "";
  char id[24] = "";
  int nonAscii = 0, ascii = 0;        // in the title, to decide if it can be shown on the bot's font
};

class SpJson {
 public:
  SpParsed out;
  void feed(char c) {
    if (inStr) { strChar((uint8_t)c); return; }
    if (inLit) {
      if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '.' || c == '-' || c == '+' || c == 'E') {
        if (litLen < 15) lit[litLen++] = c;
        return;
      }
      lit[litLen] = 0; inLit = false; value(lit, false);
    }
    switch (c) {
      case '{': case '[': push(c == '['); break;
      case '}': case ']': if (depth > 0) depth--; break;
      case ':': expectKey[depth] = false; break;
      case ',': if (isArr[depth]) arrIdx[depth]++; else expectKey[depth] = true; break;
      case '"': inStr = true; strLen = 0; esc = false; uni = 0; nonA = 0; asc = 0; break;
      case ' ': case '\n': case '\r': case '\t': break;
      default: inLit = true; litLen = 0; lit[litLen++] = c; break;
    }
  }

 private:
  static const int MAXD = 10;
  int depth = 0;
  bool isArr[MAXD + 1] = { false }, expectKey[MAXD + 1] = { false };
  int arrIdx[MAXD + 1] = { 0 };
  char key[MAXD + 1][24] = { { 0 } };
  bool inStr = false, esc = false, inLit = false;
  int uni = 0, uniVal = 0, nonA = 0, asc = 0, u8need = 0, u8val = 0;
  char str[64]; int strLen = 0;
  char lit[16]; int litLen = 0;

  void push(bool arr) {
    if (depth < MAXD) depth++;
    isArr[depth] = arr; expectKey[depth] = !arr; arrIdx[depth] = 0; key[depth][0] = 0;
  }
  void add(char ch) { if (strLen < (int)sizeof(str) - 1) str[strLen++] = ch; }
  // one character (Unicode code point) -> the bot's plain font; accents lose their marks, others become '?'
  void addCode(int cp) {
    static const char LAT1[] = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty";   // U+00C0..U+00FF
    char ch = 0;
    if (cp >= 32 && cp < 127) ch = (char)cp;
    else if (cp >= 0xC0 && cp <= 0xFF) ch = LAT1[cp - 0xC0];
    else if (cp == 0x2018 || cp == 0x2019 || cp == 0xB4) ch = '\'';
    else if (cp == 0x201C || cp == 0x201D) ch = '"';
    else if (cp == 0x2013 || cp == 0x2014) ch = '-';
    else if (cp == 0x2026) { add('.'); add('.'); ch = '.'; }
    if (ch) { add(ch); if (ch > ' ') asc++; } else { add('?'); nonA++; }
  }
  void strChar(uint8_t c) {
    if (uni) {                                              // \uXXXX
      int v = (c >= '0' && c <= '9') ? c - '0' : (c | 32) >= 'a' && (c | 32) <= 'f' ? (c | 32) - 'a' + 10 : 0;
      uniVal = uniVal * 16 + v;
      if (++uni == 5) { uni = 0; addCode(uniVal); }
      return;
    }
    if (esc) {
      esc = false;
      switch (c) { case 'u': uni = 1; uniVal = 0; return; case 'n': case 't': case 'r': add(' '); return; default: add((char)c); return; }
    }
    if (c == '\\') { esc = true; return; }
    if (c == '"') { str[strLen] = 0; inStr = false; endString(); return; }
    if (c >= 0x80) {                                        // UTF-8: rebuild the character from its bytes
      if (c >= 0xF0) { u8need = 3; u8val = c & 0x07; }
      else if (c >= 0xE0) { u8need = 2; u8val = c & 0x0F; }
      else if (c >= 0xC0) { u8need = 1; u8val = c & 0x1F; }
      else if (u8need > 0) { u8val = (u8val << 6) | (c & 0x3F); if (--u8need == 0) addCode(u8val); }
      return;
    }
    add((char)c);
    if (c > ' ') asc++;
  }
  void endString() {
    if (!isArr[depth] && expectKey[depth]) {               // it was a key
      strncpy(key[depth], str, 23); key[depth][23] = 0;
      return;
    }
    value(str, true);
  }
  bool k(int d, const char* name) const { return d >= 1 && d <= MAXD && !strcmp(key[d], name); }
  void value(const char* v, bool isString) {
    // depth 1: {"is_playing":..., "currently_playing_type":..., "item":{...}}
    if (depth == 1 && k(1, "is_playing") && !isString) { out.playing = !strcmp(v, "true"); out.gotPlaying = true; }
    else if (depth == 1 && k(1, "currently_playing_type") && isString) { strncpy(out.type, v, sizeof(out.type) - 1); }
    else if (depth == 2 && k(1, "item") && k(2, "name") && isString) {
      strncpy(out.title, v, sizeof(out.title) - 1); out.nonAscii = nonA; out.ascii = asc;
    }
    else if (depth == 2 && k(1, "item") && k(2, "id") && isString) { strncpy(out.id, v, sizeof(out.id) - 1); }
    else if (depth == 4 && k(1, "item") && k(2, "artists") && isArr[3] && arrIdx[3] == 0 && k(4, "name") && isString) {
      strncpy(out.artist, v, sizeof(out.artist) - 1);
    }
    else if (depth == 3 && k(1, "item") && k(2, "show") && k(3, "name") && isString && !out.artist[0]) {
      strncpy(out.artist, v, sizeof(out.artist) - 1);       // podcasts: the show name in place of an artist
    }
  }
};
