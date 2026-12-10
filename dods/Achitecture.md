# T-QT Pro Dice Roller — Architecture

## Overview
A standalone, fast-rolling tabletop dice roller built with C++17 and PlatformIO for the **LILYGO T-QT Pro** (`ESP32-S3FN4R2`, 0.85" 128x128 IPS LCD, 1:1 square aspect ratio). Designed for single-handed operation, crisp 128x128 pixel/dither/particle visuals, 5 themed skins with unique crit/fail animations, a 2px top battery bar, rapid post-roll screen sleep, and non-destructive wake behavior.

## Hardware & Pin Responsibilities
- **MCU:** ESP32-S3FN4R2 (4MB Flash, 2MB PSRAM, Wi-Fi/BLE kept disabled for battery endurance).
- **Display:** 0.85" 128x128 color IPS LCD (`GC9107` SPI + backlight pin control).
- **Battery Sense (`IO4`):** ADC voltage sampling for the 2px top status bar (`BATTERY_BAR_H = 2`).
- **Roll Button (`IO47`):** Dedicated roll trigger (short press rolls active die).
- **Die / Skin Button (`IO0`):**
  - Short press: Cycle active die (`d20`, `d12`, `d10`, `d8`, `d6`, `d4`, `d100`, `Coin`).
  - Long press: Cycle active dice skin/theme.
  - Note: `IO0` is an ESP32-S3 strapping pin—do not hold low during power-up or reset.
- **Haptics:** None (vibration motor omitted).

## Module Boundaries
- `platformio.ini`: PlatformIO Arduino/C++17 build configuration with `TFT_eSPI` and `BoardConfig.h` auto-included.
- `include/BoardConfig.h`: Pin assignments, battery divider/voltage bounds, and timing constants (isolated so board-batch display pin adjustments stay in one file).
- `include/DiceTypes.h`: Enums (`DieType`, `DiceSkin`, `AppPhase`), `RollOutcome`, `GlitterSpec`, `AppState`, and helper accessors.
- `include/DisplayEngine.h` & `src/DisplayEngine.cpp`: 128x128 16-bit (`RGB565`) `TFT_eSprite` framebuffer (`32 KB`), animated splash screen, button guide screen (`IO0` and `IO47` labels/arrows), 2px top battery bar, distinct die silhouettes, glitter/dither/shimmer layers, per-skin crit/fail animations, and display sleep/wake.
- `include/AppController.h` & `src/AppController.cpp`: Debounced button state machine, `IO0` short/long press handling, `IO47` roll trigger, roll timing, periodic battery sampling, 4000 ms idle sleep timer, and `justWokeConsumed` wake guard.
- `src/main.cpp`: Clean `setup()` and `loop()` entrypoint delegating to `AppController`.

## Boot, Sleep & Wake Rules
1. **First Boot Only:** Plays a brief animated splash screen (~1600 ms), transitions to a control guide screen (~1800 ms) with arrows/labels for `IO0` and `IO47`, and enters the dice roller.
2. **Fast Sleep:** After a roll settles, a 4000 ms idle timer runs (with active outcome/glitter animation updates) before turning off the backlight and putting the LCD into sleep mode (`SLPIN`), keeping `lastRoll` in memory.
3. **Wake Behavior:** The **first** valid button press while asleep only wakes the display (`SLPOUT` + backlight on), renders the settled `lastRoll` without replaying the splash/guide, and consumes that press so no accidental roll or die/skin change occurs while verifying the previous roll.