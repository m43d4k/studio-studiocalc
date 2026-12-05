# StudioCalc

音楽制作に必要な時間・周波数・音程を計算するユーティリティプラグイン。

## 基本仕様

- フォーマット：CLAP / VST3
- 対応環境：macOS / Apple Silicon
- DSP処理なし（オーディオパススルー）
- レイテンシゼロ
- 機能ごとに専用タブを設け、Time、Pitch、Interval の順に表示する。

## Time タブ

BPMに基づく時間・周波数の計算。

- ホストのBPMに自動追従し、ホストの拍子を表示
- BPMが取得できないときは計算結果をダッシュで表示
- Note lengthsとLFO ratesをサブタブで切り替え、選択中のサブタブを保存
- 両サブタブに1/1〜1/512の通常音符・付点音符・三連符を表示し、Note lengthsは時間（ms）、LFO ratesは周波数（Hz）を表示
- Hall・Large Room・Small Room・TightのPre-delay・Decay・Totalを表示。合計はそれぞれ四分音符8・4・2・1個分。 [AudioCalc Delay & Reverb](https://audiocalc.warfarcana.com/delay-reverb)

## Pitch タブ

ノート・MIDI番号・周波数の対応表。

- ノート名
- MIDIノート番号
- 周波数（Hz）
- MIDI 0〜127の一覧を縦にスクロールしてオクターブをまたいで参照。表示位置を保存
- 行をクリックして選択し、Shift＋↑で1オクターブ低い音、Shift＋↓で1オクターブ高い音へ移動
- Yamaha基準のノート表記（MIDI 60 = C3）
- 基準周波数の変更（初期値：A3 = 440 Hz）

## Interval タブ

FromとToの各行に12音のボタンを並べ、選択した音を強調する。
上行・下行それぞれの最短の半音数と音程を並べて表示する。

- CからGは上行7半音・完全5度、下行5半音・完全4度
- 同じ音名を選ぶと両方向とも0半音・同度

## 共通仕様

- CLAP版とVST3版で機能・UIを共通化
- 計算結果をリアルタイムに更新
- 数値クリックでクリップボードにコピー
- 選択中のタブ・入力値・表示設定を保存
- シンプルで視認性の高いGUI
