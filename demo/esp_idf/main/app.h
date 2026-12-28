// SPDX-License-Identifier: Apache-2.0
// What the demo does, the same for Arduino and ESP-IDF: call begin() once, update() all
// the time, and type() for every character that comes in.
#pragma once
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "board.h"
#include "screen.h"
#include "voices.h"

constexpr char kGreeting[] = "こんにちは。この日本語はこの小さなマイコンで生成しています。Hello world.";
constexpr int kVolume = 50;  // 0 to 100, at start

class App {
 public:
  void begin() {
    vTaskPrioritySet(nullptr, 6);  // above the voices, so that the display and the buttons do not wait for them
    const bool sound = board_.begin();
    board_.volume(kVolume);
    screen_.begin(board_.display());
    printf("\nThree voices for the ESP32, on %s%s\n", board_.name(), sound ? "" : ", without a speaker");
    printf("Type a text to hear it. /mame /kome /awa: change the voice, /volume 0-100, /stop\n");
    select(MAME);
  }

  void update() {
    const Board::Input in = board_.read();
    const int tab = in.touched ? screen_.tab(in.x, in.y) : in.button;
    if (tab >= 0 || in.next) starting_ = false;
    if (tab >= 0) select((Sister)tab);
    else if (in.next) select((Sister)((voices_.current() + 1) % SISTERS));
    else if (in.touched || in.again) { stop(); say(kGreeting); }

    screen_.mouth(sound_.level());
    if (speaking_ && !voices_.busy()) {
      speaking_ = false;
      sound_.finish();
      if (voices_.failed()) { fail(); return; }
      starting_ = false;
      const Report r = voices_.report();
      screen_.report(r);
      printf("%s: %.2f s of speech, %.2f s of work for each, first sample after %d ms, %d KB of RAM, %u gaps\n",
             kSisters[voices_.current()].name, r.seconds, r.realtime, r.first_ms, r.ram_kb, sound_.gaps());
    }
  }

  void type(char c) {
    if (c != '\n' && c != '\r') { if (typed_ < sizeof line_ - 1) line_[typed_++] = c; return; }
    line_[typed_] = 0;
    if (typed_) enter();
    typed_ = 0;
  }

 private:
  void enter() {
    starting_ = false;
    if (line_[0] != '/') { say(line_); return; }
    for (int i = 0; i < SISTERS; i++) if (!strcmp(line_ + 1, kSisters[i].name)) { select((Sister)i); return; }
    if (!strncmp(line_, "/volume ", 8)) board_.volume(atoi(line_ + 8));
    else if (!strcmp(line_, "/stop")) stop();
    else printf("unknown: %s\n", line_);
  }

  /// Changes the voice and lets it introduce itself.
  void select(Sister s) {
    stop();
    screen_.show(s);
    screen_.sentence("");
    screen_.info(kSisters[s].about);
    if (!voices_.select(s, sound_)) { fail(); return; }
    printf("%s is ready\n", kSisters[s].name);
    say(kGreeting);
  }

  void say(const char *text) {
    if (!voices_.say(text)) { fail(); return; }
    speaking_ = true;
    screen_.sentence(text);
    printf("%s: %s\n", kSisters[voices_.current()].name, text);
  }

  void stop() { voices_.stop(); sound_.stop(); speaking_ = false; }

  void fail() {
    printf("%s: error %s\n", kSisters[voices_.current()].name, voices_.error());
    screen_.info("エラー", voices_.error());
    // Without PSRAM there may be no room for mame. Do not begin with an error, try the next one.
    const int next = voices_.current() + 1;
    if (starting_ && next < SISTERS) select((Sister)next);
  }

  Board board_;
  Sound sound_;
  Voices voices_;
  Screen screen_;
  char line_[1024];
  size_t typed_ = 0;
  bool speaking_ = false;
  bool starting_ = true;  // until the first voice has spoken or one was chosen
};
