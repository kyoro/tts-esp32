# tts-esp32 — ESP32 だけで話す、日本語音声合成の3姉妹

> 🏠 **総合案内（このページ）** ・ 🫘 [mame](https://github.com/kyoro/mame-tts-esp32)（表現力） ・ 🍚 [kome](https://github.com/kyoro/kome-tts-esp32)（バランス） ・ 🌾 [awa](https://github.com/kyoro/awa-tts-esp32)（最小）

ESP32 の中だけで、漢字かな交じりの日本語を声にするライブラリ集の案内所です。ネットワークも、専用の音声チップも要りません。大きさの違う3つから、作りたいものに合わせて選べます。

**[▶ 3つの声を聴き比べる](https://kyoro.github.io/tts-esp32/)** | [選び方](docs/choose.md) | [比較とベンチマーク](docs/compare.md) | [デモを動かす](demo/README.md) | [開発の経緯](docs/story.md) | [English](README.en.md)

<p align="center"><img src="docs/images/screens.png" alt="デモの画面。mame、kome、awa を切り替えて話す" width="600"></p>

## どれを使う？

| | 🫘 [mame-tts-esp32](https://github.com/kyoro/mame-tts-esp32) | 🍚 [kome-tts-esp32](https://github.com/kyoro/kome-tts-esp32) | 🌾 [awa-tts-esp32](https://github.com/kyoro/awa-tts-esp32) |
|---|---|---|---|
| ひとことで | **表現力** | **バランス** | **最小・最速** |
| こんなときに | 声を選びたい。英語も話させたい | 自由な文章を読ませたい | 空きが少ない。決まった文と数字を読ませたい |
| 声 | 男性2・女性2 | 女性1（大きさ3種類） | 1（作り方の違う2種類） |
| 漢字の読み | 253 KB のモデル | mame と同じモデル | 5.6 KB のモデル（1,050字） |
| 英語 | 英語の発音で話す | 片仮名読み（8,898語） | 簡単な規則か、1文字ずつ |
| フラッシュ | 709 KB | 326〜474 KB（仮名だけなら 52 KB） | **39 KB** |
| RAM | 269 KB | 89〜226 KB（仮名だけなら 59 KB） | **27 KB** |
| 1秒の声を作る時間 | 0.54 秒 | 0.46〜0.53 秒 | **0.31 秒** |

フラッシュ、RAM、時間は ESP32-S3 での実測です（[条件とほかのチップの値](docs/compare.md)）。

**迷ったら kome** から始めてください。3つの使い方はほぼ同じなので、あとから乗り換えられます。

## 対応するチップ

1秒の声を作るのにかかる時間です。**1秒未満なら、話しながら作って間に合います。**

| | mame | kome（`kome` / `kome-min`） | awa |
|---|---:|---:|---:|
| ESP32-P4（400 MHz） | 0.30 秒 | 0.30 / 0.21 秒 | 0.16 秒 |
| ESP32-S3（240 MHz） | 0.54 秒 | 0.53 / 0.38 秒 | 0.31 秒 |
| ESP32 無印（240 MHz） | 0.94 秒 | 0.92 / 0.52 秒 | 0.33 秒 |
| ESP32-C3（160 MHz） | **1.47 秒** | **1.15** / 0.64 秒 | 0.56 秒 |

太字は間に合わない組み合わせです。その場合も、先に全部作ってから鳴らせば使えます。S2、C5、C6、H2 では試していません。

## 3行で話す

どの姉妹も、`begin()`、`attach()`、`say()` の3つで話します。

```cpp
#include <KomeTTS.h>          // mame なら MameTTS、awa なら AwaTTS
#include <KomeTTS_Boards.h>

I2SClass i2s;
KomeTTS tts;

void setup() {
  komeBeginAudio(i2s, KomeBoard{4, 5, 6});   // I2S アンプの BCLK, LRCLK, DIN
  tts.begin();
  tts.attach(i2s, 2);
  tts.say("こんにちは。小さなマイコンで話しています。");   // すぐに戻り、裏で話します
}

void loop() {}
```

ライブラリの入れ方と全関数の説明は、それぞれのリポジトリにあります。Arduino と ESP-IDF の両方で使えます。

| | 入れ方と概要 | Arduino リファレンス | ベンチマーク全件 | 移植の記録 |
|---|---|---|---|---|
| mame | [README](https://github.com/kyoro/mame-tts-esp32) | [arduino.md](https://github.com/kyoro/mame-tts-esp32/blob/main/docs/arduino.md) | [bench.md](https://github.com/kyoro/mame-tts-esp32/blob/main/docs/bench.md) | [porting.md](https://github.com/kyoro/mame-tts-esp32/blob/main/docs/porting.md) |
| kome | [README](https://github.com/kyoro/kome-tts-esp32) | [arduino.md](https://github.com/kyoro/kome-tts-esp32/blob/main/docs/arduino.md) | [bench.md](https://github.com/kyoro/kome-tts-esp32/blob/main/docs/bench.md) | [porting.md](https://github.com/kyoro/kome-tts-esp32/blob/main/docs/porting.md) |
| awa | [README](https://github.com/kyoro/awa-tts-esp32) | [arduino.md](https://github.com/kyoro/awa-tts-esp32/blob/main/docs/arduino.md) | [bench.md](https://github.com/kyoro/awa-tts-esp32/blob/main/docs/bench.md) | [porting.md](https://github.com/kyoro/awa-tts-esp32/blob/main/docs/porting.md) |

## 画面付きのボードで試す

3つを1つのファームウェアに入れた[デモ](demo/README.md)があります。画面で選ぶと、その声で自己紹介します。シリアルモニターに打った文も、選んでいる声で話します。

| ボード | 確認 |
|---|---|
| Freenove ESP32-S3 Display 2.8" タッチ版（FNK0104B。CYD の仲間） | 実機 |
| M5Stack Core（BASIC / Gray / Fire）、Core2、CoreS3 / CoreS3 SE、Cardputer、Tab5 | ビルドのみ。**実機では未確認** |

```sh
git clone https://github.com/kyoro/tts-esp32.git
cd tts-esp32
pio run -d demo/arduino -e cyd_s3 -t upload -t monitor
```

ほかのボード、Arduino IDE、ESP-IDF での動かし方は [demo/README.md](demo/README.md) へ。

## なぜ作ったか

ESP32 で気軽に使える、本格的な日本語の音声合成を整えたい。それがこのプロジェクトの動機です。2026年の終わりに、驚くほど小さな日本語の音声合成が、ブラウザやパソコン向けに相次いで公開されました。その成果をマイコンの上へ運び、同じ使い方と同じ測り方でそろえたのが、この3姉妹です。くわしくは[開発の経緯](docs/story.md)へ。

## 源流と謝辞

声も読みも、すべて先人の成果です。作者の皆さんに、心から感謝します。

| 姉妹 | 移植元 | 作者 | 受け継いだもの |
|---|---|---|---|
| 🫘 mame | [mame-tts](https://github.com/shunmoridev/mame-tts) | shunmoridev さん | 声、読み、英語のモデルと計算方法 |
| 🍚 kome | [kome-tts](https://github.com/satoru-net/kome-tts) | satorunet さん | 3つの大きさの声。読みは mame-tts のもの |
| 🌾 awa | [awa-tts](https://github.com/sizumita/awa-tts) | sizumita さん | 2 KB の声と 5.6 KB の漢字の読み |

その土台には、[chibi-tts](https://github.com/simulacra-inc/chibi-tts)（simulacra-inc、Sakasegawa さん）、[tiny-voca](https://github.com/n4ze3m/tiny-voca)（Muhammed Nazeem さん）、[Irodori-TTS](https://huggingface.co/Aratako/Irodori-TTS-v4.1-Small)（Aratako さん）、[Haqumei](https://github.com/o24s/haqumei)（o24s さん）をはじめ、多くの公開された成果があります。[系譜とすべての謝辞](docs/story.md#源流の系譜)にまとめました。

> 3姉妹はどれも**非公式の移植版**で、上に挙げたプロジェクトの作者が作成・承認・サポートするものではありません。移植版の不具合は、上流ではなく各姉妹のリポジトリへお願いします。

## このリポジトリについて

- ここにあるのは、案内とデモです。**ライブラリの本体は、3つのリポジトリにあります**
- 声や読み、ライブラリの不具合は各姉妹の Issue へ、デモとこの案内のことはここの Issue へお願いします
- [Apache License 2.0](LICENSE)。Copyright 2026 Kyosuke Inoue。デモを組み込んだファームウェアを配るときは、[NOTICE](NOTICE) と、3姉妹それぞれの `LICENSE`、`NOTICE`、`LICENSES/` を一緒に渡してください
- 本人の明確な同意を得ない声の模倣やなりすまし、偽情報の拡散には使わないでください（上流からのお願いです。ライセンスに条件を加えるものではありません）
