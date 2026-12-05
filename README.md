# StudioCalc

音楽制作に必要な時間・周波数・音程を計算するユーティリティプラグイン。

## Features

- Time：BPMに基づくディレイ・リバーブタイムの計算
- Pitch：ノート名・MIDI番号・周波数の対応表
- Interval：2つの音名を選び、上行・下行の半音数と音程を比較

## Platform

- macOS（Apple Silicon）
- CLAP / VST3

## ビルド

Xcodeのコマンドラインツール、Git、CMake 3.22以降、Ninjaを使用する。初回の構成時にJUCEとCLAPラッパーのソースを取得する。

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

生成されたバンドルを対応するプラグインフォルダにコピーし、DAWで再スキャンする。

| 形式 | ビルド出力 | ユーザー用プラグインフォルダ |
| --- | --- | --- |
| CLAP | `build/StudioCalc_artefacts/Release/CLAP/StudioCalc.clap` | `~/Library/Audio/Plug-Ins/CLAP` |
| VST3 | `build/StudioCalc_artefacts/Release/VST3/StudioCalc.vst3` | `~/Library/Audio/Plug-Ins/VST3` |

## テスト

音価、周波数、音程、MIDIノートの範囲を確認する。

```sh
ctest --test-dir build --output-on-failure
```

機能の詳細は [仕様書](SPEC.md) を参照。
