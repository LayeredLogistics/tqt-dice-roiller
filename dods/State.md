# Project State: T-QT Pro Dice Roller

## Current Status
- **Phase:** Visual & Hardware Bring-Up Checkpoint Reached — Boots, Runs, and Upgraded Visuals Confirmed
- **Compiles & Runs:** Yes — 4MB flash config (`platformio.ini`), `-DUSE_HSPI_PORT` SPI crash fix, null-safe sprite guards, LILYGO T-QT Pro display pins/backlight polarity (`BoardConfig.h`), and enhanced multi-faceted dice + per-skin effects (`DisplayEngine.h`/`.cpp`) are in place.

## Confirmed Decisions
- PlatformIO + VS Code workflow (`C++17`, `TFT_eSPI`, 4MB flash size).
- Target board: LILYGO T-QT Pro (`ESP32-S3FN4R2`, 128x128 IPS LCD, `IO0` left button, `IO47` right/KEY button, `IO4` battery sense).
- No vibration motor, no roll history/stats overlay, and no advantage/disadvantage modes.
- `IO47` short press = dedicated roll; `IO0` short press = cycle die (`d20`, `d12`, `d10`, `d8`, `d6`, `d4`, `d100`, `Coin`); `IO0` long press = cycle skin (`Liquid Core`, `Brushed Brass`, `Chrome Shimmer`, `Ember Magma`, `Frost Crystal`).
- Upgraded `DisplayEngine` adds multi-faceted die bodies, inner facet/bevel lines, rounded readout badges, richer per-skin shimmer/glitter/dither motion, and per-skin crit/max and fail/1 animations.
- Initial boot shows animated splash (~1.6s) -> button instruction screen with arrows (~1.8s) -> roller; waking from sleep skips splash/guide, shows settled `lastRoll`, and consumes the first press.
- 2px top battery indicator bar sampled from `IO4`.

## Immediate Next Task
- Flash the upgraded `DisplayEngine` build to the T-QT Pro and verify button cycling (`d20`..`Coin` and all 5 skins), crit/fail animations, 2px battery bar, and post-sleep first-press wake behavior on hardware.