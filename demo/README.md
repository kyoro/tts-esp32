# デモ：3つの声を1台で

[← 案内に戻る](../README.md) | [English](#english)

mame、kome、awa を1つのファームウェアに入れ、画面で切り替えます。起動したときと切り替えたときに、選んだ声が自動で話します。

> こんにちは。この日本語はこの小さなマイコンで生成しています。Hello world.

シリアルモニターに文を打つと、選んでいる声で話します。話し終わると、1秒の声を作るのにかかった時間、最初の音までの時間、使ったRAMを画面に出します。

**同じ動きを、Arduino と ESP-IDF の両方で書いています。**

| | 場所 |
|---|---|
| Arduino | [arduino/ThreeVoices](arduino/ThreeVoices) |
| ESP-IDF | [esp_idf](esp_idf) |

## 操作

| ボード | 声を選ぶ | もう一度話す |
|---|---|---|
| Freenove FNK0104B、CoreS3、Tab5 | 上のタブをタッチ | タブの下をタッチ |
| Core（BASIC / Gray / Fire） | ボタン A、B、C ＝ mame、kome、awa | 同じボタン |
| Core2 | 上のタブをタッチ、または画面下の丸印 A、B、C | タブの下をタッチ |
| Cardputer | G0 ボタンを押すと次の声 | G0 を長押し |

シリアル（115200 baud、改行付きで送信）:

| 入力 | 動き |
|---|---|
| 文章 | 選んでいる声で話す |
| `/mame` `/kome` `/awa` | 声を変える |
| `/volume 30` | 音量（0〜100、起動時は 50） |
| `/stop` | 話すのをやめる |

## ボードと確認の状況

ボードの種類は起動時に自動で見分けます。

| ボード | PlatformIO の環境 | ESP-IDF のターゲット | 確認 |
|---|---|---|---|
| Freenove ESP32-S3 Display 2.8" タッチ版（FNK0104B） | `cyd_s3` | `esp32s3` | **実機**（Arduino、ESP-IDF とも） |
| M5Stack Core（BASIC / Gray / Fire） | `m5_core` | `esp32` | ビルドのみ |
| M5Stack Core2 | `m5_core2` | `esp32` | ビルドのみ |
| M5Stack CoreS3 / CoreS3 SE | `m5_cores3` | `esp32s3` ＋ `sdkconfig.quad` | ビルドのみ |
| M5Stack Cardputer / Cardputer ADV | `m5_cardputer` | `esp32s3` ＋ `sdkconfig.quad` | ビルドのみ。**mame はメモリ不足で動かない見込み**（下記） |
| M5Stack Tab5（チップの版が 3.0 より前） | `m5_tab5` | `esp32p4` | ビルドのみ |

**PSRAM のない S3 では、mame は動きません。** FNK0104B の PSRAM を使わずに Cardputer 用のファームウェアを動かして確かめたところ、kome と awa は途切れずに話し、mame は画面と音声の処理と合わせるとメモリが足りませんでした。そのため、起動時の声がメモリ不足で動かないときは、自動で次の声に進みます。mame のライブラリだけなら PSRAM なしでも動きます。無印 ESP32 で PSRAM のない BASIC と Gray で mame が動くかは、確かめていません。

M5Stack での動作報告を歓迎します。[Issue](https://github.com/kyoro/tts-esp32/issues) で、機種と、動いたかどうかを教えてください。

FNK0104B のほかの「CYD」（ESP32-2432S028R など、無印 ESP32 の黄色いボード）は、画面、タッチ、音声の回路が違うため、このままでは動きません。

## Arduino で動かす

### PlatformIO

```sh
pio run -d demo/arduino -e cyd_s3 -t upload -t monitor
```

ライブラリは自動で入ります。`cyd_s3` を、上の表の環境に変えてください。

### Arduino IDE

1. ボードマネージャーで **esp32**（Espressif Systems、3.3 以降）を入れる
2. ライブラリマネージャーで **M5Unified** を入れる（M5GFX も一緒に入ります）
3. [mame-tts-esp32](https://github.com/kyoro/mame-tts-esp32)、[kome-tts-esp32](https://github.com/kyoro/kome-tts-esp32)、[awa-tts-esp32](https://github.com/kyoro/awa-tts-esp32) を、それぞれ Code → Download ZIP で保存し、「スケッチ → ライブラリをインクルード → .ZIP形式のライブラリをインストール」で入れる
4. `demo/arduino/ThreeVoices/ThreeVoices.ino` を開き、Tools を次のように選んで書き込む

| ボード | Board | PSRAM | そのほか |
|---|---|---|---|
| FNK0104B | ESP32S3 Dev Module | **OPI PSRAM** | USB CDC On Boot: Enabled、Flash Size: 16MB |
| Core | M5Core | BASIC は不要 | |
| Core2 | M5Core2 | Enabled | |
| CoreS3 | M5CoreS3 | QSPI PSRAM | USB CDC On Boot: Enabled |
| Cardputer | M5Cardputer | なし | USB CDC On Boot: Enabled |
| Tab5 | M5Tab5 | Enabled | USB CDC On Boot: Enabled |

Partition Scheme は、どれも **3 MB 以上のアプリが入るもの**（Huge APP など）を選びます。

## ESP-IDF で動かす

ESP-IDF 5.5 で確かめています。部品は自動でダウンロードされます。

```sh
cd demo/esp_idf
idf.py set-target esp32s3
idf.py flash monitor
```

CoreS3 と Cardputer は、オクタルでない PSRAM の設定を足します。

```sh
idf.py -DSDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.quad" set-target esp32s3 flash monitor
```

## しくみ

| ファイル | 役割 |
|---|---|
| [voices.h](arduino/ThreeVoices/voices.h) | 3つのライブラリを1つの使い方にまとめる。**組み込みの参考には、まずここを** |
| [board.h](arduino/ThreeVoices/board.h) | 画面、スピーカー、タッチとボタン。ボードの判別 |
| [screen.h](arduino/ThreeVoices/screen.h) | 画面の描画。240×135 から 1280×720 まで |
| [app.h](arduino/ThreeVoices/app.h) | 全体の動き。挨拶の文と最初の音量はここで変える |

この4つは Arduino と ESP-IDF で同じ内容です。どちらのフォルダーも、それだけをコピーして使えるように、両方に置いています。

- メモリに載せるのは、選んでいる1つだけです。切り替えるたびに前の声を片付けます
- 漢字の読みのモデル（253 KB）は mame と kome で同じなので、1つを共用します
- 無印 ESP32 では、画面に時間を残すため、kome の声を `kome-30k` にしています
- awa には「生成」の読みを1語登録しています。登録しないと読み違えるためです。`addWord()` の使い方の例でもあります
- 画面の文字は約 4,400 字です。それ以外の字は表示されませんが、声には影響しません

## English

One firmware with mame, kome and awa. Choose one on the display and it introduces itself; what you type in the serial monitor is spoken by the chosen one. There is an [Arduino sketch](arduino/ThreeVoices) and an [ESP-IDF project](esp_idf) that do the same.

- PlatformIO: `pio run -d demo/arduino -e cyd_s3 -t upload -t monitor`. The other environments are `m5_core`, `m5_core2`, `m5_cores3`, `m5_cardputer` and `m5_tab5`
- ESP-IDF 5.5: `cd demo/esp_idf && idf.py set-target esp32s3 && idf.py flash monitor`. For CoreS3 and Cardputer add `-DSDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.quad"`
- Touch a tab, press button A, B or C, or click G0 on the Cardputer to change the voice. Serial commands: `/mame`, `/kome`, `/awa`, `/volume 0-100`, `/stop`
- Run on a Freenove FNK0104B. **On the M5Stack boards it has only been built, not run.** Reports are welcome
- Without PSRAM on an ESP32-S3, as on the Cardputer, mame does not fit next to the display and the sound; the demo then goes on to kome
