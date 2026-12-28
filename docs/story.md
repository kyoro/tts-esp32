# 開発の経緯と、源流への謝辞

[← 案内に戻る](../README.md)

## 動機

**ESP32 シリーズで気軽に使える、本格的な日本語のエッジ TTS を整えたい。** 3姉妹はここから始まりました。

「気軽に」は、手元のボードにライブラリを入れて、`say("こんにちは。")` と書けば話すこと。「本格的」は、漢字かな交じりの文をそのまま渡せて、アクセントも付くこと。「エッジ」は、文をどこにも送らず、マイコンの中だけで済むことです。

## 3姉妹ができるまで

2026年12月の終わり、小さな日本語の音声合成が続けて公開されました。約 634 KB で日本語と英語を話す mame-tts、声を圧縮時 15.8 KB まで縮めた kome-tts、そして声が 2 KB の awa-tts です。どれもブラウザやパソコンで動くもので、その小ささなら、マイコンにも載るはずでした。

1. **mame-tts-esp32**: JavaScript の mame-tts を C++ に書き直しました。最初に動いた版は、S3 で1秒の声に 1.015 秒かかり、わずかに間に合いませんでした。ベクトル命令で書き直し、遅さの本当の原因が乱数の表の読み方だったことを突き止めて、0.564 秒まで縮めました
2. **kome-tts-esp32**: mame の土台に kome-tts の小さな声を載せました。英単語の辞書を 194 KB から 53 KB に詰め直し、仮名だけの最小構成はフラッシュ 52 KB、RAM 59 KB になりました
3. **awa-tts-esp32**: 声が 2 KB まで小さくなると、モデルより計算の作業場所のほうが大きくなります。そこで作業場所を削り、フラッシュ 39 KB、RAM 27 KB に収めました
4. **無印 ESP32 と C3 へ**（各 1.1.0）: 無印は積和命令と2つのコアで、小数の計算回路がない C3 は整数だけの計算で動かしました。C3 では mame と、いちばん大きい kome の声が実時間に届かず、そのことも数字で載せています
5. **tts-esp32**: 3つがそろったので、選び方と比較をまとめ、1つの画面で聴き比べられるデモを作りました

うまくいかなかったことも含めた記録は、それぞれの porting.md にあります: [mame](https://github.com/kyoro/mame-tts-esp32/blob/main/docs/porting.md)、[kome](https://github.com/kyoro/kome-tts-esp32/blob/main/docs/porting.md)、[awa](https://github.com/kyoro/awa-tts-esp32/blob/main/docs/porting.md)。

## 大切にしたこと

- **モデルには手を加えない。** 声と読みの重みは、上流のファイルと1バイトも変わりません（kome の英単語の表だけは、中身を変えずに詰め直しています）。変えたのは計算のしかたです
- **上流と比べて確かめる。** 読みと波形を上流の出力と照合し、違いが出たところは理由と一緒に記録しました
- **測った数字だけを載せる。** 間に合わない組み合わせも、確かめていないことも、そのまま書きます
- **使い方をそろえる。** 3つの間を行き来できるように、関数の名前と動きをできるだけ同じにしました

## 源流の系譜

```mermaid
flowchart TD
  irodori[Irodori-TTS<br>日本語の声の源] --> chibi[chibi-tts]
  voca[tiny-voca<br>英語 TTS] --> chibi
  chibi --> mame[mame-tts]
  chibi --> kome[kome-tts]
  mame --> kome
  chibi -. 着想 .-> awa[awa-tts]
  kome -. 着想 .-> awa
  mame ==> m[🫘 mame-tts-esp32]
  kome ==> k[🍚 kome-tts-esp32]
  awa ==> a[🌾 awa-tts-esp32]
```

太い矢印がこのプロジェクトの移植、点線は awa-tts が着想の元として挙げているものです。

### 移植元

- **[mame-tts](https://github.com/shunmoridev/mame-tts)**（shunmoridev さん、Apache-2.0）— 声、日本語と英語の読み、音を作る計算。読みのモデル mame-yomi は kome でも使っています
- **[kome-tts](https://github.com/satoru-net/kome-tts)**（satorunet さん、Apache-2.0）— 日本語の1つの声に絞った、3つの大きさの音響モデル
- **[awa-tts](https://github.com/sizumita/awa-tts)**（sizumita さん、Apache-2.0）— 2 KB の声と、辞書を使わない 5.6 KB の漢字の読み

### その土台

- **[chibi-tts](https://github.com/simulacra-inc/chibi-tts)**、**[chibi-yomi](https://github.com/simulacra-inc/chibi-yomi)**（simulacra-inc、Sakasegawa さん）— mame と kome の声の教師、音を作るしくみ、英単語の片仮名読み
- **[tiny-voca](https://github.com/n4ze3m/tiny-voca)**（Muhammed Nazeem さん）— chibi-tts の出発点となった英語の TTS
- **[Irodori-TTS](https://huggingface.co/Aratako/Irodori-TTS-v4.1-Small)**（Aratako さん）— chibi-tts が学んだ日本語の合成音声
- **[Kokoro-82M](https://huggingface.co/hexgrad/Kokoro-82M)**（hexgrad さん）— mame の英語の声の教師
- **[Haqumei](https://github.com/o24s/haqumei)**（o24s さん）— mame-yomi の読みとアクセントの教師
- **[mecab-ipadic](https://github.com/taku910/mecab/tree/master/mecab-ipadic)**（奈良先端科学技術大学院大学）、**[CMUdict](https://github.com/cmusphinx/cmudict)**（カーネギーメロン大学）— 読みと発音の辞書

### デモと開発環境

- **[M5Unified](https://github.com/m5stack/M5Unified)**、**[M5GFX](https://github.com/m5stack/M5GFX)**（M5Stack）と、その描画の元になった **[LovyanGFX](https://github.com/lovyan03/LovyanGFX)**（lovyan03 さん）
- **[ESP-IDF](https://github.com/espressif/esp-idf)**（Espressif）、**[Arduino core for ESP32](https://github.com/espressif/arduino-esp32)**、**[pioarduino](https://github.com/pioarduino/platform-espressif32)**

何を使い、何を変えたかの正確な記述は、各姉妹の NOTICE（[mame](https://github.com/kyoro/mame-tts-esp32/blob/main/NOTICE)、[kome](https://github.com/kyoro/kome-tts-esp32/blob/main/NOTICE)、[awa](https://github.com/kyoro/awa-tts-esp32/blob/main/NOTICE)）にあります。

小さな音声合成に挑み、その成果を公開してくださった皆さんに、あらためて感謝します。ここにあるのは、その続きをマイコンの上で書いたものです。
