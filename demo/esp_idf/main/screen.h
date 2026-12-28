// SPDX-License-Identifier: Apache-2.0
// Three tabs, a grain that speaks, the sentence, and what it took. Fits displays from
// 240 x 135 to 1280 x 720. The size of the grain stands for the size of the sister.
#pragma once
#include <M5Unified.h>
#include <stdio.h>
#include <string.h>
#include "voices.h"

class Screen {
 public:
  void begin(lgfx::LovyanGFX &display) {
    d_ = &display; w_ = d_->width(); h_ = d_->height();
#if CONFIG_IDF_TARGET_ESP32P4
    big_ = h_ >= 600;
#endif
    line_ = big_ ? 44 : 19;
    tab_ = h_ < 200 ? 28 : h_ / 6;
    info_ = h_ < 200 ? line_ : 2 * line_ + 4;
    if (w_ > h_) {  // the grain on the left, the sentence on the right
      stage_ = {0, tab_, h_ < 200 ? 84 : w_ * 2 / 5, h_ - tab_ - info_};
      text_ = {stage_.w + 4, tab_ + (h_ < 200 ? 4 : 12), w_ - stage_.w - 8, h_ - tab_ - info_ - 8};
    } else {
      const int rest = h_ - tab_ - info_;
      stage_ = {0, tab_, w_, rest * 55 / 100};
      text_ = {8, tab_ + stage_.h, w_ - 16, rest - stage_.h};
    }
    d_->fillScreen(kBack);
  }

  void show(Sister s) {
    sister_ = s; mouth_ = -1;
    d_->startWrite();
    for (int i = 0; i < SISTERS; i++) {
      const int x = i * w_ / SISTERS, w = w_ / SISTERS;
      d_->fillRect(x, 0, w + 1, tab_, kBack);
      if (i == s) d_->fillRoundRect(x + 2, 2, w - 4, tab_ - 4, 6, color(i));
      else d_->drawRoundRect(x + 2, 2, w - 4, tab_ - 4, 6, color(i));
      font(); d_->setTextDatum(middle_center); d_->setTextColor(i == s ? kDark : color(i));
      d_->drawString(kSisters[i].name, x + w / 2, tab_ / 2 + 1);
    }
    d_->fillRect(stage_.x, stage_.y, stage_.w, stage_.h, kBack);
    const int cx = centerX(), cy = centerY(), r = radius();
    if (s == MAME) { d_->fillEllipse(cx, cy, r, r * 4 / 5, color(s)); }
    if (s == KOME) { d_->fillEllipse(cx, cy, r * 3 / 4, r, color(s)); }
    if (s == AWA) { d_->fillCircle(cx, cy, r, color(s)); }
    const int eye = r / 10 + 1;
    d_->fillCircle(cx - r / 3, cy - r / 4, eye, kDark);
    d_->fillCircle(cx + r / 3, cy - r / 4, eye, kDark);
    d_->endWrite();
    mouth(0);
  }

  /// level: 0 to 32767
  void mouth(int level) {
    const int r = radius(), most = r / 4;
    int open = level * most / 12000;
    if (open > most) open = most;
    if (open == mouth_) return;
    mouth_ = open;
    const int cx = centerX(), cy = centerY() + r / 4;
    d_->startWrite();
    d_->fillRect(cx - r / 3 - 1, cy - most - 1, 2 * (r / 3) + 3, 2 * most + 3, color(sister_));
    d_->fillEllipse(cx, cy, r / 3, open + 1, kMouth);
    d_->endWrite();
  }

  /// The sentence, broken into lines. What does not fit is left out.
  void sentence(const char *text) {
    d_->startWrite();
    d_->fillRect(text_.x, text_.y, text_.w, text_.h, kBack);
    font(); d_->setTextColor(kText); d_->setTextDatum(top_left);
    char row[192];
    size_t n = 0;
    int y = text_.y;
    row[0] = 0;
    while (*text && y + line_ <= text_.y + text_.h) {
      size_t len = 1;
      while ((text[len] & 0xc0) == 0x80) len++;
      if (n + len >= sizeof row) break;
      memcpy(row + n, text, len); row[n + len] = 0;
      if (n && d_->textWidth(row) > text_.w) {
        size_t cut = n;  // do not break a word of Latin letters
        if (*text > ' ') while (cut && row[cut - 1] > ' ') cut--;
        if (!cut) cut = n;
        char rest[sizeof row];
        const size_t kept = n - cut;
        memcpy(rest, row + cut, kept);
        row[cut] = 0; d_->drawString(row, text_.x, y);
        memcpy(row, rest, kept); n = kept; row[n] = 0;
        y += line_;
        if (*text == ' ') text++;
        continue;
      }
      n += len; text += len;
    }
    if (n && y + line_ <= text_.y + text_.h) d_->drawString(row, text_.x, y);
    d_->endWrite();
  }

  /// One or two lines at the bottom. The second is left out on small displays.
  void info(const char *first, const char *second = "") {
    d_->startWrite();
    d_->fillRect(0, h_ - info_, w_, info_, kBack);
    font(); d_->setTextDatum(top_left); d_->setTextColor(kDim);
    d_->drawString(first, 4, h_ - info_);
    if (info_ > line_) d_->drawString(second, 4, h_ - info_ + line_);
    d_->endWrite();
  }
  void report(const Report &r) {
    char a[96], b[96];
    if (h_ < 200) snprintf(a, sizeof a, "%.2f秒/秒 %dms %dKB", r.realtime, r.first_ms, r.ram_kb);
    else snprintf(a, sizeof a, "1秒の声を %.2f 秒で合成", r.realtime);
    snprintf(b, sizeof b, "最初の音 %d ms  RAM %d KB", r.first_ms, r.ram_kb);
    info(a, b);
  }

  /// The tab at x, y, or -1
  int tab(int x, int y) const { return y >= 0 && y < tab_ && x >= 0 && x < w_ ? x * SISTERS / w_ : -1; }

 private:
  struct Rect { int x, y, w, h; };
  static constexpr uint32_t kBack = 0x101820u, kDark = 0x202020u, kText = 0xFFFFFFu, kDim = 0xA0B0C0u, kMouth = 0x803030u;
  static uint32_t color(int s) { return s == MAME ? 0x8CC84Bu : s == KOME ? 0xF4F0E6u : 0xF2C14Eu; }
  void font() {
#if CONFIG_IDF_TARGET_ESP32P4
    if (big_) { d_->setFont(&fonts::lgfxJapanGothicP_40); return; }
#endif
    d_->setFont(&fonts::lgfxJapanGothicP_16);
  }
  int centerX() const { return stage_.x + stage_.w / 2; }
  int centerY() const { return stage_.y + stage_.h / 2; }
  int radius() const {
    const int most = (stage_.w < stage_.h ? stage_.w : stage_.h) / 2 - 8;
    return sister_ == MAME ? most : sister_ == KOME ? most * 3 / 4 : most / 2;
  }

  lgfx::LovyanGFX *d_ = nullptr;
  int w_ = 0, h_ = 0, line_ = 0, tab_ = 0, info_ = 0, mouth_ = -1;
  bool big_ = false;
  Rect stage_ = {}, text_ = {};
  Sister sister_ = MAME;
};
