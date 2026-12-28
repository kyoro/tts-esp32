// SPDX-License-Identifier: Apache-2.0
// Display, speaker and input. The board is found at start:
//   M5Stack Core (BASIC, Gray, Fire), Core2, CoreS3, Cardputer, Tab5: by M5Unified
//   Freenove ESP32-S3 Display 2.8 inch, touch version (FNK0104B): by the class below
#pragma once
#include <M5Unified.h>
#include <stdlib.h>
#include <lgfx/v1/panel/Panel_LCD.hpp>
#include <lgfx/v1/touch/Touch_FT5x06.hpp>

#if CONFIG_IDF_TARGET_ESP32S3
/// The CYD-style board of Freenove. M5Unified does not know it, but its parts can be used.
namespace freenove {
constexpr int kSda = 16, kScl = 15, kCodec = 0x18, kTouch = 0x38, kAmp = 1, kTouchReset = 18;

struct Panel_ILI9341 : public lgfx::Panel_LCD {
  Panel_ILI9341() { _cfg.memory_width = _cfg.panel_width = 240; _cfg.memory_height = _cfg.panel_height = 320; }
  const uint8_t *getInitCommands(uint8_t list) const override {
    static constexpr uint8_t commands[] = {
        0xC0, 1, 0x23, 0xC1, 1, 0x10,              // power
        0xC5, 2, 0x3E, 0x28, 0xC7, 1, 0x86,        // VCOM
        0xB1, 2, 0x00, 0x13, 0xB6, 2, 0x08, 0x82,  // frame rate, scan direction
        0x11, 0 + CMD_INIT_DELAY, 120,             // leave sleep
        0x29, 0 + CMD_INIT_DELAY, 20,              // display on
        0xFF, 0xFF};
    return list == 0 ? commands : nullptr;
  }
};

class Display : public lgfx::LGFX_Device {
  lgfx::Bus_SPI bus_;
  Panel_ILI9341 panel_;
  lgfx::Light_PWM light_;
  lgfx::Touch_FT5x06 touch_;

 public:
  Display() {
    auto b = bus_.config();
    b.spi_host = SPI2_HOST; b.freq_write = 40000000; b.pin_sclk = 12; b.pin_mosi = 11; b.pin_miso = 13; b.pin_dc = 46;
    bus_.config(b); panel_.setBus(&bus_);
    auto p = panel_.config();
    p.pin_cs = 10; p.pin_rst = -1; p.invert = true; p.rgb_order = false; p.readable = false; p.offset_rotation = 2;
    panel_.config(p);
    auto l = light_.config();
    l.pin_bl = 45; l.freq = 12000; l.pwm_channel = 7;
    light_.config(l); panel_.setLight(&light_);
    auto t = touch_.config();
    t.x_max = 239; t.y_max = 319; t.i2c_port = 0; t.i2c_addr = kTouch; t.pin_sda = kSda; t.pin_scl = kScl; t.freq = 400000;
    t.offset_rotation = 2;  // the touch panel is mounted the other way up than the display
    touch_.config(t); panel_.setTouch(&touch_);
    setPanel(&panel_);
  }
};

inline bool codec(uint8_t reg, uint8_t value) { return lgfx::i2c::writeRegister8(0, kCodec, reg, value, 0, 400000).has_value(); }

/// True on this board: the codec and the touch panel answer on its I2C pins.
inline bool found() {
  lgfx::pinMode(kTouchReset, lgfx::pin_mode_t::output);
  lgfx::gpio_lo(kTouchReset); lgfx::delay(10); lgfx::gpio_hi(kTouchReset); lgfx::delay(200);
  uint8_t none = 0;
  const bool yes = lgfx::i2c::init(0, kSda, kScl).has_value() && lgfx::i2c::transactionWrite(0, kCodec, &none, 1, 100000).has_value() &&
                   lgfx::i2c::transactionWrite(0, kTouch, &none, 1, 100000).has_value();
  if (!yes) { lgfx::i2c::release(0); lgfx::pinMode(kTouchReset, lgfx::pin_mode_t::input); }
  return yes;
}

/// The ES8311 as an I2S slave, clocked from BCLK. The register values follow
/// Espressif's es8311 driver (Apache-2.0, github.com/espressif/esp-bsp).
inline bool begin(m5::Speaker_Class &speaker) {
  auto c = speaker.config();
  c.pin_bck = 5; c.pin_ws = 7; c.pin_data_out = 8; c.sample_rate = 24000; c.stereo = true; c.magnification = 1;
  c.i2s_port = I2S_NUM_0;
  speaker.config(c);
  if (!speaker.begin()) return false;
  static const uint8_t setup[][2] = {
      {0x00, 0x1f}, {0x00, 0x00}, {0x00, 0x80}, {0x01, 0xbf}, {0x02, 0x18}, {0x03, 0x10}, {0x04, 0x10}, {0x05, 0x00},
      {0x06, 0x03}, {0x07, 0x00}, {0x08, 0xff}, {0x09, 0x0c}, {0x0a, 0x0c}, {0x0d, 0x01}, {0x0e, 0x02}, {0x12, 0x00},
      {0x13, 0x10}, {0x31, 0x00}, {0x37, 0x08}, {0x32, 0xb0}};
  for (const auto &r : setup) {
    if (!codec(r[0], r[1])) return false;
    if (r[1] == 0x1f) lgfx::delay(20);  // reset
  }
  lgfx::pinMode(kAmp, lgfx::pin_mode_t::output); lgfx::gpio_lo(kAmp);  // amplifier on
  return true;
}
}  // namespace freenove
#endif

/// Takes samples from a voice and hands them to the speaker, 21 ms at a time.
class Sound {
 public:
  size_t write(const uint8_t *bytes, size_t size) {
    const int16_t *pcm = (const int16_t *)bytes;
    for (size_t left = size / 2; left;) {
      const size_t n = left < kBlock - used_ ? left : kBlock - used_;
      memcpy(block_[next_] + used_, pcm, n * 2);
      used_ += n; pcm += n; left -= n;
      if (used_ == kBlock) flush();
    }
    return size;
  }
  /// Plays what is left at the end of a text. Not while a voice is writing.
  void finish() { flush(); started_ = false; }
  void stop() { M5.Speaker.stop(0); used_ = 0; started_ = false; }
  bool playing() const { return M5.Speaker.isPlaying((uint8_t)0) != 0; }
  int level() const { return playing() ? level_ : 0; }  // 0 to 32767, for the mouth
  unsigned gaps() const { return gaps_; }  // how often the speaker ran dry in the middle of a text

 private:
  void flush() {
    if (!used_) return;
    int peak = 0;
    for (size_t i = 0; i < used_; i++) { const int v = abs(block_[next_][i]); if (v > peak) peak = v; }
    level_ = peak;
    if (started_ && !playing()) gaps_ = gaps_ + 1;
    started_ = true;
    M5.Speaker.playRaw(block_[next_], used_, 24000, false, 1, 0);  // waits while two blocks are queued
    next_ = (next_ + 1) % 3;
    used_ = 0;
  }

  static constexpr size_t kBlock = 512;
  int16_t block_[3][kBlock];  // one is playing, one is queued, one is being filled
  size_t used_ = 0;
  int next_ = 0;
  bool started_ = false;
  volatile int level_ = 0;
  volatile unsigned gaps_ = 0;
};

class Board {
 public:
  bool begin() {
#if CONFIG_IDF_TARGET_ESP32S3
    if (freenove::found()) {
      auto *d = new freenove::Display;
      d->init(); d->setBrightness(160);
      display_ = d; name_ = "Freenove FNK0104B";
      return freenove::begin(M5.Speaker);
    }
#endif
    auto c = M5.config();
    c.internal_mic = false; c.internal_imu = false; c.output_power = false;
    M5.begin(c);
    m5_ = true; display_ = &M5.Display;
    switch (M5.getBoard()) {
      case m5::board_t::board_M5Stack: name_ = "M5Stack Core"; break;
      case m5::board_t::board_M5StackCore2: name_ = "M5Stack Core2"; break;
      case m5::board_t::board_M5StackCoreS3: name_ = "M5Stack CoreS3"; break;
      case m5::board_t::board_M5StackCoreS3SE: name_ = "M5Stack CoreS3 SE"; break;
      case m5::board_t::board_M5Cardputer: name_ = "M5Cardputer"; break;
      case m5::board_t::board_M5CardputerADV: name_ = "M5Cardputer ADV"; break;
      case m5::board_t::board_M5Tab5: name_ = "M5Stack Tab5"; break;
      default: name_ = "another board";
    }
    if (display_->width() < display_->height() && display_->height() >= 1000) display_->setRotation(3);  // Tab5: on its long side
    return M5.Speaker.isEnabled() && M5.Speaker.begin();
  }

  lgfx::LGFX_Device &display() { return *display_; }
  const char *name() const { return name_; }
  /// 0 to 100
  void volume(int percent) { M5.Speaker.setVolume((percent < 0 ? 0 : percent > 100 ? 100 : percent) * 255 / 100); }

  struct Input {
    bool touched = false;  // the finger has just come down, at x, y
    int x = 0, y = 0;
    int button = -1;       // 0, 1, 2: A, B, C of the boards with three buttons
    bool next = false, again = false;  // boards with one button: click, hold
  };
  Input read() {
    Input in;
    if (m5_) {
      M5.update();
      if (M5.getBoard() == m5::board_t::board_M5Stack || M5.getBoard() == m5::board_t::board_M5StackCore2) {
        if (M5.BtnA.wasPressed()) in.button = 0;
        if (M5.BtnB.wasPressed()) in.button = 1;
        if (M5.BtnC.wasPressed()) in.button = 2;
      } else {
        in.next = M5.BtnA.wasClicked();
        in.again = M5.BtnA.wasHold();
      }
    }
    lgfx::touch_point_t p;
    const bool down = display_->getTouch(&p) > 0 && p.y < display_->height();
    in.touched = down && !down_;
    down_ = down;
    in.x = p.x; in.y = p.y;
    return in;
  }

 private:
  lgfx::LGFX_Device *display_ = nullptr;
  const char *name_ = "";
  bool m5_ = false, down_ = false;
};
