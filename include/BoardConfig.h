#pragma once

#include <Arduino.h>

// ============================================================================
// LILYGO T-QT Pro (ESP32-S3FN4R2) Hardware & Timing Configuration
// Verified against Xinyuan-LilyGO/T-QT Setup211_LilyGo_T_QT_Pro_S3.h
// ============================================================================

// Buttons (active-low with internal pull-ups)
// IO0 is left button (short: cycle die, long: cycle skin) - avoid holding low at boot
// IO47 is right/KEY button (dedicated short-press roll trigger)
constexpr int PIN_BTN_MODE = 0;
constexpr int PIN_BTN_ROLL = 47;

// Battery voltage ADC sense pin (IO4 on T-QT Pro)
constexpr int PIN_BATTERY_ADC = 4;
constexpr float BATTERY_DIVIDER_RATIO = 2.0f;
constexpr float BATTERY_MIN_VOLTS = 3.30f;
constexpr float BATTERY_MAX_VOLTS = 4.20f;

// ----------------------------------------------------------------------------
// TFT_eSPI 128x128 Display Configuration (LILYGO T-QT Pro)
// ----------------------------------------------------------------------------
#ifndef USE_HSPI_PORT
  #define USE_HSPI_PORT
#endif

#ifndef GC9A01_DRIVER
  #define GC9A01_DRIVER
#endif

#ifndef CGRAM_OFFSET
  #define CGRAM_OFFSET
#endif

#ifndef DISABLE_ALL_LIBRARY_WARNINGS
  #define DISABLE_ALL_LIBRARY_WARNINGS
#endif

#ifndef TFT_WIDTH
  #define TFT_WIDTH 128
#endif

#ifndef TFT_HEIGHT
  #define TFT_HEIGHT 128
#endif

#ifndef TFT_MISO
  #define TFT_MISO -1
#endif

#ifndef TFT_MOSI
  #define TFT_MOSI 2
#endif

#ifndef TFT_SCLK
  #define TFT_SCLK 3
#endif

#ifndef TFT_CS
  #define TFT_CS 5
#endif

#ifndef TFT_DC
  #define TFT_DC 6
#endif

#ifndef TFT_RST
  #define TFT_RST 1
#endif

#ifndef TFT_BL
  #define TFT_BL 10
#endif

#ifndef PIN_BL
  #define PIN_BL TFT_BL
#endif

// T-QT Pro backlight is active-LOW (0 = ON, 1 = OFF)
#ifndef TFT_BACKLIGHT_ON
  #define TFT_BACKLIGHT_ON 0
#endif

#ifndef SPI_FREQUENCY
  #define SPI_FREQUENCY 27000000
#endif

// Required TFT_eSPI fonts used by DisplayEngine
#ifndef LOAD_GLCD
  #define LOAD_GLCD
#endif
#ifndef LOAD_FONT2
  #define LOAD_FONT2
#endif
#ifndef LOAD_FONT4
  #define LOAD_FONT4
#endif

// Standard MIPI DCS command fallbacks
#ifndef TFT_SWRST
  #define TFT_SWRST 0x01
#endif
#ifndef TFT_CASET
  #define TFT_CASET 0x2A
#endif
#ifndef TFT_PASET
  #define TFT_PASET 0x2B
#endif
#ifndef TFT_RAMWR
  #define TFT_RAMWR 0x2C
#endif
#ifndef TFT_RAMRD
  #define TFT_RAMRD 0x2E
#endif
#ifndef TFT_INVOFF
  #define TFT_INVOFF 0x20
#endif
#ifndef TFT_INVON
  #define TFT_INVON 0x21
#endif
#ifndef TFT_INIT_DELAY
  #define TFT_INIT_DELAY 0x80
#endif

// Screen dimensions and 2px top battery indicator bar
constexpr int SCREEN_W = 128;
constexpr int SCREEN_H = 128;
constexpr int BATTERY_BAR_H = 2;

// Button & animation timings (milliseconds)
constexpr uint32_t DEBOUNCE_MS = 35;
constexpr uint32_t LONG_PRESS_MS = 600;
constexpr uint32_t SPLASH_DURATION_MS = 1600;
constexpr uint32_t GUIDE_DURATION_MS = 1800;
constexpr uint32_t ROLL_DURATION_MS = 620;
constexpr uint32_t ROLL_FRAME_MS = 45;
constexpr uint32_t OUTCOME_ANIM_MS = 850;
constexpr uint32_t SCREEN_SLEEP_IDLE_MS = 4000;
constexpr uint32_t BATTERY_SAMPLE_MS = 5000;