# StudioCalc

音楽制作に使う時間・周波数・音程を DAW 上で確認できるユーティリティプラグイン。

## 機能

- **Time** — DAW の BPM に基づくディレイタイム、リバーブタイム、LFO 周波数の計算
- **Pitch** — ノート名・MIDI 番号・周波数の対応表
- **Interval** — 2音間の半音数と音程の計算（上行・下行）

## 対応環境

- macOS（Apple Silicon）
- CLAP / VST3

## ビルドとインストール

Xcode のコマンドラインツール、Git、CMake 3.22 以降、Ninja を使用する。リポジトリのルートで次のコマンドを実行する。初回の構成時に JUCE と CLAP ラッパーのソースを取得する。

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

ローカルのソースを使う場合は、`CMakeLists.txt` の指定と同じ版を用意し、上の構成コマンドに `-DFETCHCONTENT_SOURCE_DIR_JUCE=/path/to/JUCE` と `-DFETCHCONTENT_SOURCE_DIR_CLAP_JUCE_EXTENSIONS=/path/to/clap-juce-extensions` を追加する。CLAP ラッパーには `clap-libs/clap` と `clap-libs/clap-helpers` が必要になる。参照先は `build/CMakeCache.txt` に保存され、mise の各タスクでも再利用される。

使用する形式のバンドルを対応するプラグインフォルダにコピーし、DAW で再スキャンする。

| 形式 | ビルド出力 | ユーザー用プラグインフォルダ |
| --- | --- | --- |
| CLAP | `build/StudioCalc_artefacts/Release/CLAP/StudioCalc.clap` | `~/Library/Audio/Plug-Ins/CLAP` |
| VST3 | `build/StudioCalc_artefacts/Release/VST3/StudioCalc.vst3` | `~/Library/Audio/Plug-Ins/VST3` |

## テスト

ビルド後、リポジトリのルートで計算ロジックのテストを実行する。

```sh
ctest --test-dir build --output-on-failure
```

## macOS arm64 向けのリリース

mise と uv を使う場合は `mise run build` で上記と同じ `build/` に CLAP と VST3 をビルドできる。初回は必要に応じて uv が `.venv` を作成する。リリースの準備と公開には認証済みの GitHub CLI（`gh`）を使用する。

1. `mise run prepare-release X.Y.Z` に `v` を付けずに版番号を渡す。CMake の版番号を更新し、前回の公開タグ以降（初回は全履歴）のコミットから `release-notes/vX.Y.Z.md` の下書きを作成する。再実行時は既存のノートを保持する。
2. 計算ロジックのテスト、両形式の署名と arm64 の検証結果を確認する。配布用の `build/release/StudioCalc-vX.Y.Z-macOS-arm64.zip` には、直下に `StudioCalc.clap` と `StudioCalc.vst3` が入る。
3. ノートの先頭行を `# リリースタイトル`、以降を利用者向けの説明に仕上げ、`<!-- DRAFT -->` と作業用のコミット一覧を削除する。
4. 公開の承認後、版番号とノートを含む変更をコミットし、そのコミットを GitHub に反映する。作業ツリーがクリーンな状態で `mise run release` を実行する。
5. 公開タスクは GitHub に HEAD が存在することを確認し、再ビルドと検証後にタグを作成して ZIP 付きの GitHub Release を公開する。タスク内で `git push` は実行しない。

## ドキュメント

- 計算式、表示、操作時の挙動、プロジェクトに保存する状態は [仕様書](SPEC.md) を参照。
- リポジトリでの開発と動作確認に関する指示は [作業ルール](AGENTS.md) を参照。
