#include "DisplayEngine.h"
#include <math.h>

namespace {

constexpr float kTwoPi = 6.2831853f;

int wrapIndex(int idx, int count) {
  int r = idx % count;
  return (r < 0) ? (r + count) : r;
}

}  // namespace

DisplayEngine::DisplayEngine() : canvas_(&tft_) {}

bool DisplayEngine::begin() {
  pinMode(PIN_BATTERY_ADC, INPUT);

#if defined(TFT_BL) && (TFT_BL >= 0)
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, TFT_BACKLIGHT_ON);
#endif

  tft_.init();
  tft_.setRotation(0);
  tft_.fillScreen(TFT_BLACK);

  canvas_.setColorDepth(16);
  void* buf = canvas_.createSprite(SCREEN_W, SCREEN_H);
  spriteReady_ = (buf != nullptr);
  if (!spriteReady_) {
    return false;
  }

  initGlitter(DiceSkin::LIQUID_CORE);
  asleep_ = false;
  return true;
}

float DisplayEngine::sampleBatteryPercent() {
  uint32_t rawSum = 0;
  constexpr int kSamples = 8;
  for (int i = 0; i < kSamples; ++i) {
    rawSum += static_cast<uint32_t>(analogRead(PIN_BATTERY_ADC));
  }
  const float avgRaw = static_cast<float>(rawSum) / static_cast<float>(kSamples);
  const float pinVolts = (avgRaw / 4095.0f) * 3.3f;
  const float packVolts = pinVolts * BATTERY_DIVIDER_RATIO;
  const float norm =
      (packVolts - BATTERY_MIN_VOLTS) / (BATTERY_MAX_VOLTS - BATTERY_MIN_VOLTS);
  if (norm < 0.0f) return 0.0f;
  if (norm > 1.0f) return 1.0f;
  return norm;
}

void DisplayEngine::setDisplayAsleep(bool asleep) {
  if (asleep_ == asleep) {
    return;
  }
  asleep_ = asleep;

  if (!spriteReady_) {
    return;
  }

  if (asleep_) {
#if defined(TFT_BL) && (TFT_BL >= 0)
    digitalWrite(TFT_BL, !TFT_BACKLIGHT_ON);
#endif
    tft_.writecommand(0x10);  // SLPIN
  } else {
    tft_.writecommand(0x11);  // SLPOUT
    delay(5);
#if defined(TFT_BL) && (TFT_BL >= 0)
    digitalWrite(TFT_BL, TFT_BACKLIGHT_ON);
#endif
  }
}

bool DisplayEngine::isDisplayAsleep() const {
  return asleep_;
}

SkinPalette DisplayEngine::getPalette(DiceSkin skin) const {
  switch (skin) {
    case DiceSkin::BRUSHED_BRASS:
      return {0x10A2, 0x2104, 0xA444, 0x6221, 0xFD20,
              0xFFE6, 0xD504, 0xFFF2, 0xFD20, 0xFFE0, 0x8800};
    case DiceSkin::CHROME_SHIMMER:
      return {0x1083, 0x2125, 0x6B6D, 0x39E7, 0xFFFF,
              0xE7FF, 0x9CF3, 0xFFFF, 0x87FF, 0x07FF, 0xA104};
    case DiceSkin::EMBER_MAGMA:
      return {0x1800, 0x3080, 0x5080, 0x2000, 0xFBE0,
              0xFFE0, 0xF940, 0xFFE6, 0xFBE0, 0xFD20, 0x7800};
    case DiceSkin::FROST_CRYSTAL:
      return {0x0108, 0x024E, 0x1B96, 0x09EC, 0x9FFF,
              0xFFFF, 0x57DF, 0xE7FF, 0x7FFF, 0x87FF, 0x6816};
    case DiceSkin::LIQUID_CORE:
    default:
      return {0x0087, 0x014E, 0x0A32, 0x04D9, 0x07FF,
              0x07FF, 0xFFE0, 0xFFFF, 0x07FF, 0xFFE0, 0xC800};
  }
}

void DisplayEngine::initGlitter(DiceSkin skin) {
  const SkinPalette pal = getPalette(skin);
  for (size_t i = 0; i < kGlitterCount; ++i) {
    const float idx = static_cast<float>(i);
    glitter_[i].angle = fmodf(idx * 1.17f, kTwoPi);
    glitter_[i].radius = 0.20f + 0.65f * fmodf(idx * 0.37f, 1.0f);
    glitter_[i].speed = 0.025f + 0.035f * fmodf(idx * 0.19f, 1.0f);
    glitter_[i].color = (i % 3 == 0) ? pal.glitterSecondary : pal.glitterPrimary;
    glitter_[i].size = (i % 5 == 0) ? 2 : 1;
  }
  glitterInitialized_ = true;
}

void DisplayEngine::stepGlitter(DiceSkin skin, float spinBoost,
                              uint32_t frameCounter) {
  if (!glitterInitialized_) {
    initGlitter(skin);
  }
  const SkinPalette pal = getPalette(skin);
  for (size_t i = 0; i < kGlitterCount; ++i) {
    const float dir = (i % 2 == 0) ? 1.0f : -0.8f;
    glitter_[i].angle += dir * (glitter_[i].speed + spinBoost * 0.04f);
    if (glitter_[i].angle > kTwoPi) glitter_[i].angle -= kTwoPi;
    if (glitter_[i].angle < 0.0f) glitter_[i].angle += kTwoPi;

    const float wave = sinf(glitter_[i].angle * 2.0f +
                            static_cast<float>(frameCounter) * 0.15f);
    glitter_[i].radius = 0.22f + 0.58f * (0.5f + 0.5f * wave);
    glitter_[i].color = ((frameCounter + i) % 7 == 0)
                            ? TFT_WHITE
                            : ((i % 3 == 0) ? pal.glitterSecondary
                                            : pal.glitterPrimary);
  }
}

void DisplayEngine::drawBatteryBar(float batteryPercent) {
  if (!spriteReady_) return;
  const int fillW = static_cast<int>(roundf(batteryPercent * SCREEN_W));
  canvas_.fillRect(0, 0, SCREEN_W, BATTERY_BAR_H, TFT_BLACK);

  uint16_t barColor = TFT_GREEN;
  if (batteryPercent <= 0.20f) {
    barColor = TFT_RED;
  } else if (batteryPercent <= 0.45f) {
    barColor = TFT_YELLOW;
  }

  if (fillW > 0) {
    canvas_.fillRect(0, 0, fillW, BATTERY_BAR_H, barColor);
  }
}

void DisplayEngine::drawSplashScreen(uint32_t elapsedMs,
                                     uint32_t frameCounter) {
  if (!spriteReady_) return;
  canvas_.fillSprite(0x0843);

  const int pulse = static_cast<int>(
      roundf(16.0f + 10.0f * sinf(static_cast<float>(frameCounter) * 0.22f)));
  canvas_.drawRect(6, 6, SCREEN_W - 12, SCREEN_H - 12, 0x07FF);
  canvas_.drawRect(9, 9, SCREEN_W - 18, SCREEN_H - 18, 0x2125);

  const int cx = SCREEN_W / 2;
  const int cy = 54;
  const int r = 20 + (pulse / 8);
  for (int i = 0; i < 6; ++i) {
    const float a1 = (kTwoPi * i) / 6.0f + frameCounter * 0.04f;
    const float a2 = (kTwoPi * (i + 1)) / 6.0f + frameCounter * 0.04f;
    const int x1 = cx + static_cast<int>(roundf(cosf(a1) * r));
    const int y1 = cy + static_cast<int>(roundf(sinf(a1) * r));
    const int x2 = cx + static_cast<int>(roundf(cosf(a2) * r));
    const int y2 = cy + static_cast<int>(roundf(sinf(a2) * r));
    canvas_.drawLine(x1, y1, x2, y2, TFT_CYAN);
    canvas_.drawLine(cx, cy, x1, y1, 0x39E7);
  }

  canvas_.setTextDatum(MC_DATUM);
  canvas_.setTextColor(TFT_WHITE, 0x0843);
  canvas_.drawString("T-QT PRO", cx, 88, 2);
  canvas_.setTextColor(TFT_YELLOW, 0x0843);
  canvas_.drawString("DICE ROLLER", cx, 106, 1);

  const float prog =
      fminf(1.0f, static_cast<float>(elapsedMs) / SPLASH_DURATION_MS);
  const int barW = static_cast<int>(roundf(prog * (SCREEN_W - 24)));
  canvas_.drawRect(12, 118, SCREEN_W - 24, 4, TFT_DARKGREY);
  if (barW > 0) {
    canvas_.fillRect(12, 118, barW, 4, TFT_CYAN);
  }

  canvas_.pushSprite(0, 0);
}

void DisplayEngine::drawButtonGuideScreen(uint32_t elapsedMs,
                                          uint32_t frameCounter) {
  if (!spriteReady_) return;
  (void)elapsedMs;
  canvas_.fillSprite(TFT_BLACK);

  const int bob = static_cast<int>(
      roundf(2.0f * sinf(static_cast<float>(frameCounter) * 0.25f)));

  canvas_.setTextDatum(TC_DATUM);
  canvas_.setTextColor(TFT_CYAN, TFT_BLACK);
  canvas_.drawString("CONTROLS", SCREEN_W / 2, 10, 2);

  canvas_.drawRect(6, 32, 56, 72, 0x4208);
  canvas_.setTextColor(TFT_YELLOW, TFT_BLACK);
  canvas_.drawString("IO0", 34, 37, 2);
  canvas_.setTextColor(TFT_WHITE, TFT_BLACK);
  canvas_.drawString("Tap:Die", 34, 58, 1);
  canvas_.drawString("Hold:Skin", 34, 70, 1);
  canvas_.fillTriangle(34, 96 + bob, 28, 86 + bob, 40, 86 + bob, TFT_YELLOW);

  canvas_.drawRect(66, 32, 56, 72, 0x4208);
  canvas_.setTextColor(TFT_GREEN, TFT_BLACK);
  canvas_.drawString("IO47", 94, 37, 2);
  canvas_.setTextColor(TFT_WHITE, TFT_BLACK);
  canvas_.drawString("Tap:Roll", 94, 62, 1);
  canvas_.fillTriangle(94, 96 + bob, 88, 86 + bob, 100, 86 + bob, TFT_GREEN);

  canvas_.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
  canvas_.drawString("1st press wakes", SCREEN_W / 2, 112, 1);

  canvas_.pushSprite(0, 0);
}

void DisplayEngine::drawDieBody(DieType die, DiceSkin skin, int cx, int cy,
                                int radius, float phaseAngle, int jitterX,
                                int jitterY, bool highlightCrit,
                                bool highlightFail) {
  if (!spriteReady_) return;
  const SkinPalette pal = getPalette(skin);
  const int x0 = cx + jitterX;
  const int y0 = cy + jitterY;

  uint16_t fillCol = pal.dieFill;
  uint16_t shadeCol = pal.dieShade;
  uint16_t edgeCol = pal.dieEdge;
  if (highlightCrit) {
    edgeCol = pal.critColor;
  } else if (highlightFail) {
    fillCol = pal.failColor;
    edgeCol = TFT_RED;
  }

  const int shimmerShift = static_cast<int>(roundf(sinf(phaseAngle) * 6.0f));
  for (int dy = -radius; dy <= radius; dy += 2) {
    for (int dx = -radius; dx <= radius; dx += 2) {
      if ((dx * dx + dy * dy) <= (radius * radius)) {
        const bool checker = (((dx + dy + shimmerShift) / 2) & 1) == 0;
        const bool specularBand = abs((dx + dy) - shimmerShift) <= 4;
        uint16_t c = checker ? fillCol : shadeCol;
        if (specularBand && (skin == DiceSkin::BRUSHED_BRASS ||
                             skin == DiceSkin::CHROME_SHIMMER)) {
          c = pal.glitterPrimary;
        }
        canvas_.fillRect(x0 + dx, y0 + dy, 2, 2, c);
      }
    }
  }

  switch (die) {
    case DieType::D4: {
      const int topY = y0 - radius;
      const int botY = y0 + (radius * 3) / 4;
      const int leftX = x0 - radius;
      const int rightX = x0 + radius;
      canvas_.fillTriangle(x0, topY, leftX, botY, rightX, botY, fillCol);
      canvas_.drawTriangle(x0, topY, leftX, botY, rightX, botY, edgeCol);
      canvas_.drawLine(x0, topY, x0, botY, shadeCol);
      break;
    }
    case DieType::D6: {
      const int half = (radius * 4) / 5;
      canvas_.fillRoundRect(x0 - half, y0 - half, half * 2, half * 2, 5,
                            fillCol);
      canvas_.drawRoundRect(x0 - half, y0 - half, half * 2, half * 2, 5,
                            edgeCol);
      canvas_.drawRoundRect(x0 - half + 2, y0 - half + 2, half * 2 - 4,
                            half * 2 - 4, 4, shadeCol);
      break;
    }
    case DieType::D8: {
      const int px[4] = {x0, x0 + radius, x0, x0 - radius};
      const int py[4] = {y0 - radius, y0, y0 + radius, y0};
      canvas_.fillTriangle(px[0], py[0], px[1], py[1], px[3], py[3], fillCol);
      canvas_.fillTriangle(px[2], py[2], px[1], py[1], px[3], py[3], shadeCol);
      for (int i = 0; i < 4; ++i) {
        const int ni = wrapIndex(i + 1, 4);
        canvas_.drawLine(px[i], py[i], px[ni], py[ni], edgeCol);
      }
      break;
    }
    case DieType::D10:
    case DieType::D100: {
      const int px[4] = {x0, x0 + (radius * 4) / 5, x0, x0 - (radius * 4) / 5};
      const int py[4] = {y0 - radius, y0 + radius / 5, y0 + radius,
                         y0 + radius / 5};
      canvas_.fillTriangle(px[0], py[0], px[1], py[1], px[3], py[3], fillCol);
      canvas_.fillTriangle(px[2], py[2], px[1], py[1], px[3], py[3], shadeCol);
      for (int i = 0; i < 4; ++i) {
        const int ni = wrapIndex(i + 1, 4);
        canvas_.drawLine(px[i], py[i], px[ni], py[ni], edgeCol);
      }
      if (die == DieType::D100) {
        canvas_.drawCircle(x0, y0, radius - 4, edgeCol);
      }
      break;
    }
    case DieType::COIN: {
      const float scaleX = fabsf(cosf(phaseAngle));
      const int rx = max(3, static_cast<int>(roundf(radius * scaleX)));
      canvas_.fillEllipse(x0, y0, rx, radius, fillCol);
      canvas_.drawEllipse(x0, y0, rx, radius, edgeCol);
      if (rx > 6) {
        canvas_.drawEllipse(x0, y0, rx - 3, radius - 3, shadeCol);
      }
      break;
    }
    case DieType::D12:
    case DieType::D20:
    default: {
      const int sides = (die == DieType::D12) ? 10 : 6;
      int vx[10];
      int vy[10];
      for (int i = 0; i < sides; ++i) {
        const float a = phaseAngle + (kTwoPi * i) / sides;
        vx[i] = x0 + static_cast<int>(roundf(cosf(a) * radius));
        vy[i] = y0 + static_cast<int>(roundf(sinf(a) * radius));
      }
      for (int i = 0; i < sides; ++i) {
        const int ni = wrapIndex(i + 1, sides);
        canvas_.drawLine(vx[i], vy[i], vx[ni], vy[ni], edgeCol);
        if (i % 2 == 0) {
          canvas_.drawLine(x0, y0, vx[i], vy[i], shadeCol);
        }
      }
      break;
    }
  }
}

void DisplayEngine::drawGlitterLayer(int cx, int cy, int radius, int jitterX,
                                   int jitterY, bool burstOut) {
  if (!spriteReady_) return;
  const float scale = burstOut ? 1.25f : 0.85f;
  for (size_t i = 0; i < kGlitterCount; ++i) {
    const float r = glitter_[i].radius * radius * scale;
    const int gx = cx + jitterX +
                   static_cast<int>(roundf(cosf(glitter_[i].angle) * r));
    const int gy = cy + jitterY +
                   static_cast<int>(roundf(sinf(glitter_[i].angle) * r));
    if (gx >= 2 && gx < SCREEN_W - 2 && gy >= BATTERY_BAR_H + 1 &&
        gy < SCREEN_H - 2) {
      if (glitter_[i].size > 1) {
        canvas_.fillRect(gx, gy, 2, 2, glitter_[i].color);
      } else {
        canvas_.drawPixel(gx, gy, glitter_[i].color);
      }
    }
  }
}

void DisplayEngine::drawSkinOutcomeOverlay(const RollOutcome& roll,
                                           const SkinPalette& pal,
                                           uint32_t elapsedSinceSettleMs,
                                           uint32_t frameCounter,
                                           int& outShakeX, int& outShakeY) {
  outShakeX = 0;
  outShakeY = 0;

  if (!spriteReady_ || (!roll.isCritMax && !roll.isFailMin)) {
    return;
  }

  const float prog =
      fminf(1.0f, static_cast<float>(elapsedSinceSettleMs) / OUTCOME_ANIM_MS);
  const float decay = 1.0f - prog;
  const int cx = SCREEN_W / 2;
  const int cy = SCREEN_H / 2 + 2;

  if (roll.isCritMax) {
    const int rays = 8;
    const int innerR = 26 + static_cast<int>(roundf(prog * 14.0f));
    const int outerR = 36 + static_cast<int>(roundf(prog * 24.0f));
    uint16_t rayCol = pal.critColor;

    switch (roll.skin) {
      case DiceSkin::LIQUID_CORE:
        rayCol = (frameCounter % 2 == 0) ? TFT_CYAN : TFT_YELLOW;
        break;
      case DiceSkin::BRUSHED_BRASS:
        rayCol = TFT_YELLOW;
        break;
      case DiceSkin::CHROME_SHIMMER:
        rayCol = TFT_WHITE;
        break;
      case DiceSkin::EMBER_MAGMA:
        rayCol = TFT_ORANGE;
        break;
      case DiceSkin::FROST_CRYSTAL:
        rayCol = TFT_CYAN;
        break;
      default:
        break;
    }

    if (decay > 0.10f) {
      for (int i = 0; i < rays; ++i) {
        const float a = (kTwoPi * i) / rays + frameCounter * 0.08f;
        const int x1 = cx + static_cast<int>(roundf(cosf(a) * innerR));
        const int y1 = cy + static_cast<int>(roundf(sinf(a) * innerR));
        const int x2 = cx + static_cast<int>(roundf(cosf(a) * outerR));
        const int y2 = cy + static_cast<int>(roundf(sinf(a) * outerR));
        canvas_.drawLine(x1, y1, x2, y2, rayCol);
      }
      canvas_.drawCircle(cx, cy, static_cast<int>(roundf(20.0f + prog * 34.0f)),
                         rayCol);
    }
  } else if (roll.isFailMin) {
    const int amp = static_cast<int>(roundf(4.0f * decay)) + 1;
    if (prog < 0.75f) {
      switch (roll.skin) {
        case DiceSkin::CHROME_SHIMMER:
          outShakeX = ((frameCounter % 2 == 0) ? amp : -amp);
          outShakeY = 0;
          break;
        case DiceSkin::EMBER_MAGMA:
          outShakeX = 0;
          outShakeY = ((frameCounter % 2 == 0) ? amp : -amp);
          break;
        default:
          outShakeX = ((frameCounter % 2 == 0) ? amp : -amp);
          outShakeY = ((frameCounter % 3 == 0) ? amp : -amp);
          break;
      }
      canvas_.drawRect(2, BATTERY_BAR_H + 1, SCREEN_W - 4,
                       SCREEN_H - BATTERY_BAR_H - 3, TFT_RED);
    }
  }
}

void DisplayEngine::drawValueReadout(int value, DieType die,
                                     const SkinPalette& pal, int cx, int cy,
                                     int jitterX, int jitterY) {
  if (!spriteReady_) return;
  char buf[8];
  if (die == DieType::COIN) {
    snprintf(buf, sizeof(buf), (value == 2) ? "H" : "T");
  } else {
    snprintf(buf, sizeof(buf), "%d", value);
  }

  canvas_.setTextDatum(MC_DATUM);
  canvas_.fillRect(cx + jitterX - 18, cy + jitterY - 12, 36, 24, pal.bgDark);
  canvas_.setTextColor(pal.textMain, pal.bgDark);
  canvas_.drawString(buf, cx + jitterX, cy + jitterY + 1, 4);

  canvas_.setTextDatum(TC_DATUM);
  canvas_.setTextColor(pal.textAccent, pal.bgDark);
  canvas_.drawString(getDieLabel(die), SCREEN_W / 2, 5, 1);
}

void DisplayEngine::drawRollingFrame(DieType die, DiceSkin skin,
                                     int rollingNumber, float batteryPercent,
                                     uint32_t frameCounter) {
  if (!spriteReady_) return;
  const SkinPalette pal = getPalette(skin);
  canvas_.fillSprite(pal.bgDark);
  drawBatteryBar(batteryPercent);

  stepGlitter(skin, 2.2f, frameCounter);
  const float angle = static_cast<float>(frameCounter) * 0.35f;
  const int jx = static_cast<int>(roundf(sinf(angle * 1.7f) * 2.0f));
  const int jy = static_cast<int>(roundf(cosf(angle * 1.3f) * 2.0f));

  drawDieBody(die, skin, SCREEN_W / 2, SCREEN_H / 2 + 2, 34, angle, jx, jy,
              false, false);
  drawGlitterLayer(SCREEN_W / 2, SCREEN_H / 2 + 2, 34, jx, jy, false);
  drawValueReadout(rollingNumber, die, pal, SCREEN_W / 2, SCREEN_H / 2 + 2,
                   jx, jy);

  canvas_.setTextDatum(TC_DATUM);
  canvas_.setTextColor(pal.textAccent, pal.bgDark);
  canvas_.drawString(getSkinName(skin), SCREEN_W / 2, SCREEN_H - 12, 1);

  canvas_.pushSprite(0, 0);
}

void DisplayEngine::drawSettledFrame(const RollOutcome& roll,
                                     float batteryPercent,
                                     uint32_t elapsedSinceSettleMs,
                                     uint32_t frameCounter) {
  if (!spriteReady_) return;
  const SkinPalette pal = getPalette(roll.skin);
  uint16_t bgCol = pal.bgDark;
  if (roll.isCritMax && elapsedSinceSettleMs < 220) {
    bgCol = pal.bgMid;
  } else if (roll.isFailMin && elapsedSinceSettleMs < 220) {
    bgCol = pal.failColor;
  }

  canvas_.fillSprite(bgCol);
  drawBatteryBar(batteryPercent);

  stepGlitter(roll.skin, roll.isCritMax ? 1.4f : 0.25f, frameCounter);
  int shakeX = 0;
  int shakeY = 0;
  drawSkinOutcomeOverlay(roll, pal, elapsedSinceSettleMs, frameCounter,
                         shakeX, shakeY);

  const float settleAngle =
      static_cast<float>(static_cast<int>(roll.die)) * 0.45f;
  drawDieBody(roll.die, roll.skin, SCREEN_W / 2, SCREEN_H / 2 + 2, 34,
              settleAngle, shakeX, shakeY, roll.isCritMax, roll.isFailMin);
  drawGlitterLayer(SCREEN_W / 2, SCREEN_H / 2 + 2, 34, shakeX, shakeY,
                   roll.isCritMax);
  drawValueReadout(roll.value, roll.die, pal, SCREEN_W / 2, SCREEN_H / 2 + 2,
                   shakeX, shakeY);

  canvas_.setTextDatum(TC_DATUM);
  canvas_.setTextColor(pal.textAccent, bgCol);
  canvas_.drawString(getSkinName(roll.skin), SCREEN_W / 2, SCREEN_H - 12, 1);

  canvas_.pushSprite(0, 0);
}