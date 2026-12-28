// SPDX-License-Identifier: Apache-2.0
// The three sisters behind one interface. Only one of them is in memory at a time.
#pragma once
#include <AwaTTS.h>
#include <KomeTTS.h>
#include <MameTTS.h>
#include <esp_heap_caps.h>

enum Sister { MAME, KOME, AWA, SISTERS };

struct SisterInfo { const char *name, *about; };
constexpr SisterInfo kSisters[SISTERS] = {
    {"mame", "表現力。英語も話す"},
    {"kome", "バランス"},
    {"awa", "最小"},
};

/// What the last text took. The time the speaker needs is not in it.
struct Report { float seconds, realtime; int first_ms, ram_kb; };

class Voices {
 public:
  /// Frees the last sister and loads another one. out gets mono samples, 24 kHz, 16 bit.
  template <class Out> bool select(Sister s, Out &out) {
    end();
    current_ = s; failed_ = 0;
    // Without PSRAM, memory is short: free what is not needed while text is read.
    const bool small = heap_caps_get_total_size(MALLOC_CAP_SPIRAM) == 0;
#if CONFIG_IDF_TARGET_ESP32
    const int core = 1;  // mame uses both cores of the ESP32
#else
    const int core = !xPortGetCoreID();  // not the one that draws
#endif
    switch (s) {
      case MAME: {
        mame_tts_config_t c = MAME_TTS_CONFIG_DEFAULT();
        c.low_memory = small;
        mame_ = new MameTTS;
        mame_->setVoice(MAME_TTS_MIO);
        ok_ = mame_->begin(c) && mame_->attach(out, 1, core);
        error_ = mame_->errorName();
        break;
      }
      case KOME: {
        // kome reads Japanese with the same model file as mame, so one copy in flash is enough.
        const mame_tts_blob_t yomi = mame_tts_model_yomi();
        kome_tts_config_t c = {};
#if CONFIG_IDF_TARGET_ESP32
        c.voice = kome_tts_model_voice_30k();  // leaves the ESP32 more time for the display
#else
        c.voice = kome_tts_model_voice();
#endif
        c.yomi = {yomi.data, yomi.size};
        c.words = kome_tts_model_words();
        c.low_memory = small;
        kome_ = new KomeTTS;
        ok_ = kome_->begin(c) && kome_->attach(out, 1, core);
        error_ = kome_->errorName();
        break;
      }
      default:
        awa_ = new AwaTTS;
        ok_ = awa_->begin() && awa_->attach(out, 1, core);
        // Its model for kanji has under 6 KB and reads this word wrongly. One line puts it right.
        if (ok_) awa_->addWord("生成", "セーセー");
        error_ = awa_->errorName();
    }
    if (!ok_) end();
    return ok_;
  }

  void end() {
    delete mame_; mame_ = nullptr;
    delete kome_; kome_ = nullptr;
    delete awa_; awa_ = nullptr;
  }

  /// Speaks in the background. False if it cannot, see error().
  bool say(const char *text) {
    bool ok = false;
    if (mame_) { ok = mame_->say(text); error_ = mame_->errorName(); }
    if (kome_) { ok = kome_->say(text); error_ = kome_->errorName(); }
    if (awa_) { ok = awa_->say(text); error_ = awa_->errorName(); }
    return ok;
  }
  bool busy() const { return (mame_ && mame_->busy()) || (kome_ && kome_->busy()) || (awa_ && awa_->busy()); }
  void stop() {
    if (mame_) mame_->stop();
    if (kome_) kome_->stop();
    if (awa_) awa_->stop();
  }

  /// Whether a text failed after say(), for example for want of memory. Ask when it is not busy.
  bool failed() {
    if (mame_) { mame_tts_player_stats_t s; mame_tts_player_get_stats(mame_->player(), &s); return take(s.failed, mame_tts_error_name(s.last_error)); }
    if (kome_) { kome_tts_player_stats_t s; kome_tts_player_get_stats(kome_->player(), &s); return take(s.failed, kome_tts_error_name(s.last_error)); }
    if (awa_) { awa_tts_player_stats_t s; awa_tts_player_get_stats(awa_->player(), &s); return take(s.failed, awa_tts_error_name(s.last_error)); }
    return false;
  }

  Sister current() const { return current_; }
  const char *error() const { return error_; }

  /// Ask when it is not busy.
  Report report() const {
    if (mame_) return make(mame_->stats());
    if (kome_) return make(kome_->stats());
    if (awa_) return make(awa_->stats());
    return {};
  }

 private:
  template <class S> static Report make(const S &s) {
    const float seconds = s.samples / 24000.0f;
    const float work = (s.text_us + s.encoder_us + s.decoder_us + s.vocoder_us) / 1e6f;
    return {seconds, seconds > 0 ? work / seconds : 0, (int)(s.first_audio_us / 1000), (int)(s.memory_peak / 1000)};
  }

  bool take(uint32_t failed, const char *name) {
    const bool more = failed != failed_;
    failed_ = failed;
    if (more) error_ = name;
    return more;
  }

  MameTTS *mame_ = nullptr;
  KomeTTS *kome_ = nullptr;
  AwaTTS *awa_ = nullptr;
  Sister current_ = MAME;
  bool ok_ = false;
  uint32_t failed_ = 0;
  const char *error_ = "";
};
