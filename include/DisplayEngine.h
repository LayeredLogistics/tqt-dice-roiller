#pragma once

#include <Arduino.h>
#include <TFT_eSPI.h>
#include <array>
#include "BoardConfig.h"
#include "DiceTypes.h"

struct SkinPalette {
  uint16_t bgDark;
  uint16_t bgMid;
  uint16_t dieFill;
  uint16_t dieShade;
  uint16_t dieEdge;
  uint16_t glitterPrimary;
  uint16_t glitterSecondary;
  uint16_t textMain;
  uint16_t textAccent;
  uint16_t critColor;
  uint16_t failColor;
};

class DisplayEngine {
 public:
  DisplayEngine();

  bool begin();
  float sampleBatteryPercent();

  void drawSplashScreen(uint32_t elapsedMs, uint32_t frameCounter);
  void drawButtonGuideScreen(uint32_t elapsedMs, uint32_t frameCounter);

  void drawRollingFrame(DieType die, DiceSkin skin, int rollingNumber,
                        float batteryPercent, uint32_t frameCounter);
  void drawSettledFrame(const RollOutcome& roll, float batteryPercent,
                        uint32_t elapsedSinceSettleMs, uint32_t frameCounter);

  void setDisplayAsleep(bool asleep);
  bool isDisplayAsleep() const;

 private:
  static constexpr size_t kGlitterCount = 28;

  TFT_eSPI tft_;
  TFT_eSprite canvas_;
  std::array<GlitterSpec, kGlitterCount> glitter_;
  bool spriteReady_ = false;
  bool asleep_ = false;
  bool glitterInitialized_ = false;

  void initGlitter(DiceSkin skin);
  void stepGlitter(DiceSkin skin, float spinBoost, uint32_t frameCounter);
  SkinPalette getPalette(DiceSkin skin) const;

  void drawBatteryBar(float batteryPercent);
  void drawDieBody(DieType die, DiceSkin skin, int cx, int cy, int radius,
                   float phaseAngle, int jitterX, int jitterY,
                   bool highlightCrit, bool highlightFail);
  void drawGlitterLayer(int cx, int cy, int radius, int jitterX, int jitterY,
                      bool burstOut, uint32_t frameCounter);
  void drawValueReadout(int value, DieType die, const SkinPalette& pal,
                        int cx, int cy, int jitterX, int jitterY,
                        bool highlightCrit, bool highlightFail);

  void drawSkinOutcomeOverlay(const RollOutcome& roll, const SkinPalette& pal,
                              uint32_t elapsedSinceSettleMs,
                              uint32_t frameCounter, int& outShakeX,
                              int& outShakeY);
};