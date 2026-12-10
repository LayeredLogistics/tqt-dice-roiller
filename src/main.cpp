#include <Arduino.h>
#include "AppController.h"

namespace {
AppController g_app;
bool g_appReady = false;
}  // namespace

void setup() {
  Serial.begin(115200);
  g_appReady = g_app.begin();
}

void loop() {
  if (g_appReady) {
    g_app.update();
  }
  yield();
}