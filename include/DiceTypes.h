#pragma once

#include <Arduino.h>
#include <stdint.h>

// ============================================================================
// Dice Types, Skins, and Runtime State
// ============================================================================

enum class DieType : uint8_t {
  D20 = 0,
  D12,
  D10,
  D8,
  D6,
  D4,
  D100,
  COIN,
  COUNT
};

enum class DiceSkin : uint8_t {
  LIQUID_CORE = 0,
  BRUSHED_BRASS,
  CHROME_SHIMMER,
  EMBER_MAGMA,
  FROST_CRYSTAL,
  COUNT
};

enum class AppPhase : uint8_t {
  SPLASH = 0,
  BUTTON_GUIDE,
  IDLE_READY,
  ROLLING,
  SETTLED,
  SLEEPING
};

struct RollOutcome {
  DieType die = DieType::D20;
  DiceSkin skin = DiceSkin::LIQUID_CORE;
  int value = 20;
  int maxValue = 20;
  bool isCritMax = false;
  bool isFailMin = false;
};

struct GlitterSpec {
  float angle = 0.0f;
  float radius = 0.0f;
  float speed = 0.0f;
  uint16_t color = 0xFFFF;
  uint8_t size = 1;
};

struct AppState {
  AppPhase phase = AppPhase::SPLASH;
  DieType currentDie = DieType::D20;
  DiceSkin currentSkin = DiceSkin::LIQUID_CORE;
  RollOutcome lastRoll{};
  int previewValue = 20;
  float batteryPercent = 1.0f;
  uint32_t phaseStartMs = 0;
  uint32_t lastActivityMs = 0;
  uint32_t lastRollFrameMs = 0;
  uint32_t lastBatteryMs = 0;
  uint32_t animFrameCounter = 0;
  bool justWokeConsumed = false;
};

inline int getDieSides(DieType die) {
  switch (die) {
    case DieType::D20:  return 20;
    case DieType::D12:  return 12;
    case DieType::D10:  return 10;
    case DieType::D8:   return 8;
    case DieType::D6:   return 6;
    case DieType::D4:   return 4;
    case DieType::D100: return 100;
    case DieType::COIN: return 2;
    default:            return 20;
  }
}

inline const char* getDieLabel(DieType die) {
  switch (die) {
    case DieType::D20:  return "d20";
    case DieType::D12:  return "d12";
    case DieType::D10:  return "d10";
    case DieType::D8:   return "d8";
    case DieType::D6:   return "d6";
    case DieType::D4:   return "d4";
    case DieType::D100: return "d100";
    case DieType::COIN: return "COIN";
    default:            return "d20";
  }
}

inline const char* getSkinName(DiceSkin skin) {
  switch (skin) {
    case DiceSkin::LIQUID_CORE:    return "LIQUID CORE";
    case DiceSkin::BRUSHED_BRASS:  return "BRUSHED BRASS";
    case DiceSkin::CHROME_SHIMMER: return "CHROME SHIMMER";
    case DiceSkin::EMBER_MAGMA:    return "EMBER MAGMA";
    case DiceSkin::FROST_CRYSTAL:  return "FROST CRYSTAL";
    default:                       return "LIQUID CORE";
  }
}