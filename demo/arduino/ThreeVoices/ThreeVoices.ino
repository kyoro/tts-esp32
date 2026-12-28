// SPDX-License-Identifier: Apache-2.0
// mame, kome and awa in one sketch: choose one on the display, and it speaks. What you
// type in the serial monitor (115200 baud, with a line ending) is spoken by the chosen one.
//
// Libraries: mame-tts-esp32, kome-tts-esp32, awa-tts-esp32, M5Unified (with M5GFX).
// Board settings: see the README next to this sketch.
#include <M5Unified.h>
#include "app.h"

App app;

void setup() {
  Serial.setRxBufferSize(1024);  // room for a long line
  Serial.begin(115200);
  app.begin();
}

void loop() {
  while (Serial.available()) app.type(Serial.read());
  app.update();
  delay(15);
}
