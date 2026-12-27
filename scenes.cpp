// scenes.cpp - intro scenes (wake, Wi-Fi, hi), scene targets and the main render
#include "deskbot.h"

const char* const SCENE_NAMES[] = { "wake", "wifi-search", "wifi-ok", "wifi-fail", "hi", "face" };

Scene scene = SC_WAKE;
const char* hiText = "Hi!";
bool hiPending = false;            // greet with the paw after waking from sleep
uint32_t sceneStart = 0;
bool fullIntro = true;
bool sceneGlance = false;
uint32_t toastUntil = 0;
bool toastOk = true;

void goScene(Scene s) {
  scene = s;
  sceneStart = millis();
  if (s != SC_WAKE) {
    openK = 1.0f;
    u8g2.setContrast(cfg.bright);
    contrastNow = cfg.bright; contrastSent = cfg.bright;
  }
  if (s == SC_FACE) lastInteraction = millis();
  Serial.printf("scene: %s\n", SCENE_NAMES[s]);
}

static float wakeOpen(uint32_t t) {
  if (t < 300)  return 0.06f;
  if (t < 650)  return lerpf(0.06f, 0.5f, easeOut((t - 300) / 350.0f));
  if (t < 800)  return lerpf(0.5f, 0.06f, (t - 650) / 150.0f);
  if (t < 1100) return lerpf(0.06f, 1.0f, easeOutBack((t - 800) / 300.0f));
  return 1.0f;
}

EyeShape sceneTarget(uint32_t now) {
  uint32_t t = now - sceneStart;
  EyeShape e = EXPRS[E_NEUTRAL].shape;
  sceneGlance = true;

  switch (scene) {
    case SC_WAKE:
      openK = wakeOpen(t);
      glanceTX = 0; glanceTY = 0;
      u8g2.setContrast(t < 420 ? (uint8_t)(t * cfg.bright / 420) : cfg.bright);
      if (t >= WAKE_MS) {
        if (!fullIntro) { goScene(hiPending ? SC_HI : SC_FACE); hiPending = false; }
        else goScene(wifiUp ? SC_WIFI_OK : SC_WIFI_SEARCH);
      }
      break;

    case SC_WIFI_SEARCH:
      e.w = 22; e.h = 20; e.r = 6; e.dy = 12;
      glanceTX = sinf(now * 0.003f) * 10; glanceTY = -2;
      if (wifiUp) goScene(SC_WIFI_OK);
      else if (t > WIFI_TIMEOUT_MS) goScene(SC_WIFI_FAIL);
      break;

    case SC_WIFI_OK:
      if (t < WIFI_OK_MS - 450) {
        e = EXPRS[E_HAPPY].shape; e.w = 24; e.h = 22; e.dy = 12; e.happyCut = 9;
      }
      glanceTX = 0; glanceTY = -2;
      if (t > WIFI_OK_MS) goScene(cfg.hi_intro ? SC_HI : SC_FACE);
      break;

    case SC_WIFI_FAIL:
      e = EXPRS[E_SAD].shape; e.dy = 12; e.h = 18;
      glanceTX = 0; glanceTY = -2;
      if (t > WIFI_FAIL_MS) goScene(cfg.hi_intro ? SC_HI : SC_FACE);
      break;

    case SC_HI:
      e = EXPRS[E_HAPPY].shape;
      e.dx = (t > HI_MS - 400) ? 0 : -21;
      glanceTX = 0; glanceTY = 0;
      if (t > HI_MS) goScene(SC_FACE);
      break;

    case SC_FACE:
    default:
      sceneGlance = false;
      e = faceTarget(now);
      break;
  }
  return e;
}

static void renderIntro(uint32_t now, uint32_t t, float lx, float rx, float ey, float hw, float hh) {
  switch (scene) {
    case SC_WIFI_SEARCH:
      drawWifiIcon(64, 18, (now / 280) % 4, 1.0f);
      break;

    case SC_WIFI_OK: {
      float k = (t < 350) ? lerpf(0.6f, 1.0f, easeOutBack(t / 350.0f)) : 1.0f;
      float cy = 18;
      uint32_t leave = WIFI_OK_MS - 450;
      if (t > leave) { float p = clamp01((t - leave) / 450.0f); cy = 18 - p * p * 30; }
      drawWifiIcon(64, cy, 3, k);
      if (t < leave) {
        drawCheck(80, (int)cy - 2);
        drawSparkle(46, 8, 1 + (int)(3 * fabsf(sinf(now * 0.008f))));
        drawSparkle(95, 6, 1 + (int)(3 * fabsf(sinf(now * 0.008f + 1.5f))));
        drawBlush((int)lx, (int)(ey + hh + 5));
        drawBlush((int)rx, (int)(ey + hh + 5));
      }
      break;
    }

    case SC_WIFI_FAIL:
      drawWifiIcon(64, 18, 0, 1.0f);
      u8g2.drawLine(70, 8, 76, 14);
      u8g2.drawLine(76, 8, 70, 14);
      drawTear((int)(rx + hw + 4), (int)(ey - hh + 6));
      break;

    case SC_HI: {
      float slide;
      if (t < 450) slide = easeOutBack(t / 450.0f);
      else if (t > HI_MS - 400) { float p = clamp01((t - (HI_MS - 400)) / 400.0f); slide = 1 - p * p; }
      else slide = 1.0f;
      float py = 78 + (1 - slide) * 60;
      bool waving = (t > 450 && t < HI_MS - 400);
      float phase = (t > 450) ? (t - 450) * 0.001f * 2.2f * TWO_PI : 0;
      float ang = waving ? 0.35f * sinf(phase) : 0;
      drawPaw(115, py, ang);
      if (waving && fabsf(cosf(phase)) > 0.6f) {
        drawArc(115, py, 62, -24, -10);
        drawArc(115, py, 68, -20, -12);
        drawArc(115, py, 62, 10, 24);
        drawArc(115, py, 68, 12, 20);
      }
      if (t > 550 && t < HI_MS - 350) drawHiBubble(30, 0, hiText);
      drawBlush((int)lx, (int)(ey + hh + 5));
      drawBlush((int)rx, (int)(ey + hh + 5));
      break;
    }
    default: break;
  }
}

void render(uint32_t now) {
  uint32_t t = now - sceneStart;
  float s = blinkScale(now) * openK;
  float lx = EYE_LX + cur.dx + glanceX, rx = EYE_RX + cur.dx + glanceX;
  float ey = EYE_Y + cur.dy + glanceY, hw = cur.w / 2, hh = cur.h / 2;

  u8g2.clearBuffer();

  if (portalActive) {
    drawPortal();
  } else if (scene == SC_FACE && messageShowing(now)) {
    drawMessageScreen(now);
  } else if (scene == SC_FACE && weatherCardShowing(now)) {
    drawWeatherCard(now);
  } else if (scene == SC_FACE && mode != MODE_FACE && !(mode == MODE_FOCUS && moodActFocusView())) {
    renderMode(now);
  } else if (scene == SC_FACE) {
    if (clockK <= 0.4f) {
      float faceOpen = 1.0f - (clockK / 0.4f) * 0.95f;
      drawEyes(s * faceOpen, now);
      if (clockK < 0.02f) {
        drawFx(shownFx, now);
        if (actRunning()) actDraw(now); else drawWeatherFx(now);
        mouthDraw(now);
        if (attention == AT_NIGHT) drawMiniTime();
        if (safeMode) { u8g2.setFont(u8g2_font_4x6_tf); u8g2.drawStr(1, 6, "SAFE"); }
        if (now < toastUntil) {
          drawWifiIcon(116, 12, toastOk ? 3 : 0, 0.6f);
          if (!toastOk) { u8g2.drawLine(120, 2, 124, 6); u8g2.drawLine(124, 2, 120, 6); }
        }
      }
    } else {
      float p = (clockK - 0.4f) / 0.6f;
      drawClock((int)((1.0f - easeOut(p)) * 64), now);
    }
  } else {
    drawEyes(s, now);
    renderIntro(now, t, lx, rx, ey, hw, hh);
    if (scene == SC_WAKE) {                       // firmware version, tiny, during wake-up
      u8g2.setFont(u8g2_font_4x6_tf);
      u8g2.drawStr(127 - u8g2.getStrWidth("v" FW_VERSION), 63, "v" FW_VERSION);
    }
  }
  u8g2.sendBuffer();
}
