#include "AppController.h"
#include <stdlib.h>

AppController::AppController() = default;

void AppController::initButton(ButtonTracker& btn, int pin) {
  btn.pin = pin;
  pinMode(pin, INPUT_PULLUP);
  const bool pressed = (digitalRead(pin) == LOW);
  btn.lastRawPressed = pressed;
  btn.debouncedPressed = pressed;
  btn.longPressFired = false;
  btn.lastEdgeMs = millis();
  btn.pressStartMs = pressed ? btn.lastEdgeMs : 0;
}

bool AppController::begin() {
  uint32_t seed = micros();
  seed ^= static_cast<uint32_t>(analogRead(PIN_BATTERY_ADC)) << 16;
  srand(seed);

  initButton(modeBtn_, PIN_BTN_MODE);
  initButton(rollBtn_, PIN_BTN_ROLL);

  if (!display_.begin()) {
    return false;
  }

  const uint32_t nowMs = millis();
  state_ = AppState{};
  state_.phase = AppPhase::SPLASH;
  state_.currentDie = DieType::D20;
  state_.currentSkin = DiceSkin::LIQUID_CORE;
  state_.batteryPercent = display_.sampleBatteryPercent();
  state_.phaseStartMs = nowMs;
  state_.lastActivityMs = nowMs;
  state_.lastRollFrameMs = nowMs;
  state_.lastBatteryMs = nowMs;
  state_.previewValue = getDieSides(state_.currentDie);

  state_.lastRoll.die = state_.currentDie;
  state_.lastRoll.skin = state_.currentSkin;
  state_.lastRoll.value = state_.previewValue;
  state_.lastRoll.maxValue = getDieSides(state_.currentDie);
  state_.lastRoll.isCritMax = true;
  state_.lastRoll.isFailMin = false;

  display_.drawSplashScreen(0, 0);
  return true;
}

void AppController::updateButton(ButtonTracker& btn, uint32_t nowMs,
                                 bool& outShortPress, bool& outLongPress) {
  outShortPress = false;
  outLongPress = false;

  const bool rawPressed = (digitalRead(btn.pin) == LOW);
  if (rawPressed != btn.lastRawPressed) {
    btn.lastRawPressed = rawPressed;
    btn.lastEdgeMs = nowMs;
  }

  if ((nowMs - btn.lastEdgeMs) >= DEBOUNCE_MS) {
    if (rawPressed != btn.debouncedPressed) {
      btn.debouncedPressed = rawPressed;
      if (btn.debouncedPressed) {
        btn.pressStartMs = nowMs;
        btn.longPressFired = false;
      } else {
        if (!btn.longPressFired && (nowMs - btn.pressStartMs) >= DEBOUNCE_MS) {
          outShortPress = true;
        }
        btn.longPressFired = false;
      }
    }
  }

  if (btn.debouncedPressed && !btn.longPressFired) {
    if ((nowMs - btn.pressStartMs) >= LONG_PRESS_MS) {
      btn.longPressFired = true;
      outLongPress = true;
    }
  }
}

int AppController::generateRandomFace(DieType die) const {
  const int sides = getDieSides(die);
  return (rand() % sides) + 1;
}

void AppController::startRoll(uint32_t nowMs) {
  display_.setDisplayAsleep(false);
  state_.phase = AppPhase::ROLLING;
  state_.phaseStartMs = nowMs;
  state_.lastActivityMs = nowMs;
  state_.lastRollFrameMs = nowMs;
  state_.previewValue = generateRandomFace(state_.currentDie);
  display_.drawRollingFrame(state_.currentDie, state_.currentSkin,
                            state_.previewValue, state_.batteryPercent,
                            ++state_.animFrameCounter);
}

void AppController::finishRoll(uint32_t nowMs) {
  const int maxVal = getDieSides(state_.currentDie);
  const int rolled = generateRandomFace(state_.currentDie);

  state_.lastRoll.die = state_.currentDie;
  state_.lastRoll.skin = state_.currentSkin;
  state_.lastRoll.value = rolled;
  state_.lastRoll.maxValue = maxVal;
  state_.lastRoll.isCritMax = (state_.currentDie != DieType::COIN) &&
                              (rolled == maxVal);
  state_.lastRoll.isFailMin = (state_.currentDie != DieType::COIN) &&
                              (rolled == 1);

  state_.phase = AppPhase::SETTLED;
  state_.phaseStartMs = nowMs;
  state_.lastActivityMs = nowMs;

  display_.drawSettledFrame(state_.lastRoll, state_.batteryPercent, 0,
                            ++state_.animFrameCounter);
}

void AppController::cycleDie(uint32_t nowMs) {
  const int nextIdx =
      (static_cast<int>(state_.currentDie) + 1) %
      static_cast<int>(DieType::COUNT);
  state_.currentDie = static_cast<DieType>(nextIdx);
  state_.previewValue = generateRandomFace(state_.currentDie);
  state_.lastActivityMs = nowMs;

  if (state_.phase == AppPhase::SETTLED) {
    state_.lastRoll.die = state_.currentDie;
    state_.lastRoll.skin = state_.currentSkin;
    state_.lastRoll.value = state_.previewValue;
    state_.lastRoll.maxValue = getDieSides(state_.currentDie);
    state_.lastRoll.isCritMax = false;
    state_.lastRoll.isFailMin = false;
  }

  display_.drawRollingFrame(state_.currentDie, state_.currentSkin,
                            state_.previewValue, state_.batteryPercent,
                            ++state_.animFrameCounter);
}

void AppController::cycleSkin(uint32_t nowMs) {
  const int nextIdx =
      (static_cast<int>(state_.currentSkin) + 1) %
      static_cast<int>(DiceSkin::COUNT);
  state_.currentSkin = static_cast<DiceSkin>(nextIdx);
  state_.lastActivityMs = nowMs;

  if (state_.phase == AppPhase::SETTLED) {
    state_.lastRoll.skin = state_.currentSkin;
    display_.drawSettledFrame(state_.lastRoll, state_.batteryPercent,
                              nowMs - state_.phaseStartMs,
                              ++state_.animFrameCounter);
  } else {
    display_.drawRollingFrame(state_.currentDie, state_.currentSkin,
                              state_.previewValue, state_.batteryPercent,
                              ++state_.animFrameCounter);
  }
}

void AppController::wakeFromSleep(uint32_t nowMs) {
  display_.setDisplayAsleep(false);
  state_.phase = AppPhase::SETTLED;
  state_.phaseStartMs = nowMs;
  state_.lastActivityMs = nowMs;
  state_.justWokeConsumed = true;
  display_.drawSettledFrame(state_.lastRoll, state_.batteryPercent,
                            OUTCOME_ANIM_MS, ++state_.animFrameCounter);
}

void AppController::enterSleep(uint32_t nowMs) {
  (void)nowMs;
  state_.phase = AppPhase::SLEEPING;
  state_.justWokeConsumed = false;
  display_.setDisplayAsleep(true);
}

void AppController::update() {
  const uint32_t nowMs = millis();

  if ((nowMs - state_.lastBatteryMs) >= BATTERY_SAMPLE_MS) {
    state_.lastBatteryMs = nowMs;
    state_.batteryPercent = display_.sampleBatteryPercent();
  }

  bool modeShort = false;
  bool modeLong = false;
  bool rollShort = false;
  bool rollLong = false;

  updateButton(modeBtn_, nowMs, modeShort, modeLong);
  updateButton(rollBtn_, nowMs, rollShort, rollLong);
  (void)rollLong;

  // First press after sleep only wakes and shows settled last roll;
  // consume that press so no roll or die/skin switch happens on wake.
  if (state_.phase == AppPhase::SLEEPING) {
    if (modeShort || modeLong || rollShort) {
      modeBtn_.longPressFired = true;
      rollBtn_.longPressFired = true;
      wakeFromSleep(nowMs);
    }
    return;
  }

  if (state_.justWokeConsumed) {
    if (!modeBtn_.debouncedPressed && !rollBtn_.debouncedPressed) {
      state_.justWokeConsumed = false;
    }
    return;
  }

  if (state_.phase == AppPhase::SPLASH) {
    const uint32_t elapsed = nowMs - state_.phaseStartMs;
    if (elapsed >= SPLASH_DURATION_MS || modeShort || rollShort) {
      state_.phase = AppPhase::BUTTON_GUIDE;
      state_.phaseStartMs = nowMs;
      state_.lastActivityMs = nowMs;
      display_.drawButtonGuideScreen(0, ++state_.animFrameCounter);
    } else if ((nowMs - state_.lastRollFrameMs) >= ROLL_FRAME_MS) {
      state_.lastRollFrameMs = nowMs;
      display_.drawSplashScreen(elapsed, ++state_.animFrameCounter);
    }
    return;
  }

  if (state_.phase == AppPhase::BUTTON_GUIDE) {
    const uint32_t elapsed = nowMs - state_.phaseStartMs;
    if (elapsed >= GUIDE_DURATION_MS || rollShort || modeShort) {
      state_.phase = AppPhase::SETTLED;
      state_.phaseStartMs = nowMs;
      state_.lastActivityMs = nowMs;
      display_.drawSettledFrame(state_.lastRoll, state_.batteryPercent,
                                OUTCOME_ANIM_MS, ++state_.animFrameCounter);
    } else if ((nowMs - state_.lastRollFrameMs) >= ROLL_FRAME_MS) {
      state_.lastRollFrameMs = nowMs;
      display_.drawButtonGuideScreen(elapsed, ++state_.animFrameCounter);
    }
    return;
  }

  if (rollShort) {
    startRoll(nowMs);
    return;
  }

  if (modeLong) {
    cycleSkin(nowMs);
    return;
  }

  if (modeShort) {
    cycleDie(nowMs);
    return;
  }

  if (state_.phase == AppPhase::ROLLING) {
    if ((nowMs - state_.phaseStartMs) >= ROLL_DURATION_MS) {
      finishRoll(nowMs);
    } else if ((nowMs - state_.lastRollFrameMs) >= ROLL_FRAME_MS) {
      state_.lastRollFrameMs = nowMs;
      state_.previewValue = generateRandomFace(state_.currentDie);
      display_.drawRollingFrame(state_.currentDie, state_.currentSkin,
                                state_.previewValue, state_.batteryPercent,
                                ++state_.animFrameCounter);
    }
    return;
  }

  if (state_.phase == AppPhase::SETTLED || state_.phase == AppPhase::IDLE_READY) {
    if ((nowMs - state_.lastActivityMs) >= SCREEN_SLEEP_IDLE_MS) {
      enterSleep(nowMs);
      return;
    }

    const uint32_t sinceSettle = nowMs - state_.phaseStartMs;
    if ((sinceSettle < OUTCOME_ANIM_MS || state_.lastRoll.skin == DiceSkin::LIQUID_CORE) &&
        (nowMs - state_.lastRollFrameMs) >= (ROLL_FRAME_MS * 2)) {
      state_.lastRollFrameMs = nowMs;
      display_.drawSettledFrame(state_.lastRoll, state_.batteryPercent,
                                sinceSettle, ++state_.animFrameCounter);
    }
  }
}