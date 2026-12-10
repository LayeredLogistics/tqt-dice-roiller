# Project State: T-QT Pro Dice Roller

## Current Status
- **Phase:** Initial Full Firmware Codebase Delivered (Chunks 1–5 Complete) — Ready for VS Code / PlatformIO Build & Hardware Test
- **Compiles:** Pending first PlatformIO build in VS Code (verify `BoardConfig.h` GC9107 SPI/backlight pins against your exact board batch if needed)

## Confirmed Decisions
- PlatformIO + VS Code workflow (`C++17`, `TFT_eSPI`).
- Target board: LILYGO T-QT Pro (`ESP32-S3FN4R2`, 128x128 GC9107 IPS LCD, `IO0` left button, `IO47` right/KEY button, `IO4` battery sense).
- No vibration motor, no roll history/stats overlay, and no advantage/disadvantage modes.
- `IO47` short press = dedicated roll; `IO0` short press = cycle die (`d20`, `d12`, `d10`, `d8`, `d6`, `d4`, `d100`, `Coin`); `IO0` long press = cycle skin (`Liquid Core`, `Brushed Brass`, `Chrome Shimmer`, `Ember Magma`, `Frost Crystal`).
- Each skin includes tailored colors, discrete glitter/shimmer/dither effects, and distinct crit/max and fail/1 animations.
- Initial boot shows animated splash (~1.6s) -> button instruction screen with arrows (~1.8s) -> roller; waking from sleep skips splash/guide, shows settled `lastRoll`, and consumes the first press.
- 2px top battery indicator bar sampled from `IO4`.

## Immediate Next Task
- Paste Chunks 1–4 into VS Code / PlatformIO, verify/adjust `TFT_*` pins in `include/BoardConfig.h` if needed for your T-QT Pro batch, build/flash, and test rolls, skin switching, 2px battery bar, and sleep/first-press wake behavior.