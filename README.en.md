# tts-esp32 — three sisters that speak Japanese on an ESP32 alone

> 🏠 **all three** ・ 🫘 [mame](https://github.com/kyoro/mame-tts-esp32/blob/main/README.en.md) (expressive) ・ 🍚 [kome](https://github.com/kyoro/kome-tts-esp32/blob/main/README.en.md) (balanced) ・ 🌾 [awa](https://github.com/kyoro/awa-tts-esp32/blob/main/README.en.md) (smallest)

The guide to three libraries that turn Japanese text into speech inside an ESP32, without a network or a speech chip. They differ in size; choose the one that fits.

**[▶ Listen to the three voices](https://kyoro.github.io/tts-esp32/)** | [Demo](demo/README.md#english) | [日本語](README.md)

<p align="center"><img src="docs/images/screens.png" alt="The display of the demo with mame, kome and awa" width="600"></p>

## Which one?

| | 🫘 [mame-tts-esp32](https://github.com/kyoro/mame-tts-esp32/blob/main/README.en.md) | 🍚 [kome-tts-esp32](https://github.com/kyoro/kome-tts-esp32/blob/main/README.en.md) | 🌾 [awa-tts-esp32](https://github.com/kyoro/awa-tts-esp32/blob/main/README.en.md) |
|---|---|---|---|
| In a word | **Expressive** | **Balanced** | **Smallest and fastest** |
| Choose it for | several voices, spoken English | free Japanese text | little room, fixed sentences with numbers |
| Voices | 2 male, 2 female | 1 female, in 3 sizes | 1, in 2 structures |
| Model for kanji | 253 KB | the same as mame | 5.6 KB, 1,050 kanji |
| English | with English sounds | in kana, 8,898 words | by simple rules, or spelled out |
| Flash | 709 KB | 326–474 KB (kana only: 52 KB) | **39 KB** |
| RAM | 269 KB | 89–226 KB (kana only: 59 KB) | **27 KB** |

Measured on an ESP32-S3. **If unsure, begin with kome.** All three are used in nearly the same way, with Arduino or ESP-IDF, so changing later is easy.

## Chips

Seconds of computing for one second of speech. **Below 1, it can speak while it computes.**

| | mame | kome (`kome` / `kome-min`) | awa |
|---|---:|---:|---:|
| ESP32-P4, 400 MHz | 0.30 | 0.30 / 0.21 | 0.16 |
| ESP32-S3, 240 MHz | 0.54 | 0.53 / 0.38 | 0.31 |
| ESP32, 240 MHz | 0.94 | 0.92 / 0.52 | 0.33 |
| ESP32-C3, 160 MHz | **1.47** | **1.15** / 0.64 | 0.56 |

The bold ones are too slow for that; make the whole sentence first, then play it. All values, sizes and conditions: [comparison](docs/compare.md) (Japanese, mostly tables). No listening test has been made; compare the voices [by ear](https://kyoro.github.io/tts-esp32/).

## Demo

[One firmware with all three](demo/README.md#english), for the Freenove ESP32-S3 Display 2.8" (FNK0104B), where it has been run, and for the M5Stack Core, Core2, CoreS3, Cardputer and Tab5, where it **has only been built**.

## Why

To have Japanese speech on the ESP32 family that is easy to use and good enough for real text. At the end of 2026, several astonishingly small Japanese synthesizers were published for browsers and computers. These libraries carry them to microcontrollers, with one way to use them and one way to measure them. [The whole story](docs/story.md) (Japanese).

## Thanks

The voices and readings are the work of others. Thank you to all of them.

- [mame-tts](https://github.com/shunmoridev/mame-tts) by shunmoridev, [kome-tts](https://github.com/satoru-net/kome-tts) by satorunet and [awa-tts](https://github.com/sizumita/awa-tts) by sizumita, which were ported
- [chibi-tts](https://github.com/simulacra-inc/chibi-tts) and [chibi-yomi](https://github.com/simulacra-inc/chibi-yomi) by simulacra-inc and Sakasegawa, [tiny-voca](https://github.com/n4ze3m/tiny-voca) by Muhammed Nazeem, [Irodori-TTS](https://huggingface.co/Aratako/Irodori-TTS-v4.1-Small) by Aratako, [Kokoro-82M](https://huggingface.co/hexgrad/Kokoro-82M) by hexgrad, [Haqumei](https://github.com/o24s/haqumei) by o24s, mecab-ipadic and CMUdict, on which those stand

> The three libraries are **unofficial ports**, not made, endorsed or supported by the authors named above. Report problems of a port in its own repository, not upstream.

## About this repository

It holds the guide and the demo. The libraries are in their three repositories. [Apache License 2.0](LICENSE), Copyright 2026 Kyosuke Inoue; see also [NOTICE](NOTICE).
