#pragma once

#include <Arduino.h>
#include <stdint.h>
#include "BoardConfig.h"
#include "DiceTypes.h"
#include "DisplayEngine.h"

struct ButtonTracker {
  int pin = -1;
  bool lastRawPressed = false;
  bool debouncedPressed = false;
  bool longPressFired = false;
  uint32_t lastEdgeMs = 0;
  uint32_t pressStartMs = 0;
};

class AppController {
 public:
  AppController();

  bool begin();
  void update();

 private:
  DisplayEngine display_;
  AppState state_;
  ButtonTracker modeBtn_;
  ButtonTracker rollBtn_;

  void initButton(ButtonTracker& btn, int pin);
  void updateButton(ButtonTracker& btn, uint32_t nowMs, bool& outShortPress,
                    bool& outLongPress);

  void startRoll(uint32_t nowMs);
  void finishRoll(uint32_t nowMs);
  void cycleDie(uint32_t nowMs);
  void cycleSkin(uint32_t nowMs);
  void wakeFromSleep(uint32_t nowMs);
  void enterSleep(uint32_t nowMs);

  int generateRandomFace(DieType die) const;
};