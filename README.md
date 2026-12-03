# ReviComp 76 ― FETコンプレッサー

JUCE 8 で作った、往年の FET コンプレッサー（1176タイプ）を目指したエフェクトプラグインです。ReviComp シリーズの1つです。

## このプラグインについて

- **名前**: ReviComp 76（メーカー名: keiso、プラグインコード: RC76）
- **形式**: VST3 と AU（Audio Unit）の両方をビルドします（＋ Standalone）
- **動作環境**: macOS 10.13（High Sierra）以降（Intel Mac）／ macOS 11（Big Sur）以降（Apple Silicon Mac）。ユニバーサルバイナリです。最低バージョンはビルド設定で 10.13 に固定しています（`CMAKE_OSX_DEPLOYMENT_TARGET=10.13`）

## 特徴

- 閾値は固定で、**Input を上げるほど深くかかる**実機方式
- Attack **20〜800μs** の超高速検出、Release **50〜1100ms**
- Ratio は押しボタン式 **4 / 8 / 12 / 20**、**ALL（全ボタン押し）モード**搭載
- GR後のサチュレーション段のみ **2倍オーバーサンプリング**（FET／出力トランス風の色付け）
- GRメーター、Mix（パラレルコンプ用、初期値100%）、Output

## 商標について

本プラグインは、クラシックな 1176 タイプの FET コンプレッサーに着想を得た**独自の作品**です。Universal Audio と提携・公認の関係はなく、同社の製品でもありません。製品名・画面には「1176」「Universal Audio」を使わず、音の傾向を説明するための記述的な表現としてのみ使っています。

## パラメーター

| パラメーター | 範囲 | 初期値 | 説明 |
|---|---|---|---|
| Input | 0〜100 % | 40 % | 固定閾値へのドライブ量。上げるほど深くかかります |
| Attack | 20〜800 μs（対数） | 200 μs | 時計回りで長くなります（実機の逆向きは再現していません） |
| Release | 50〜1100 ms（対数） | 200 ms | |
| Ratio | 4 / 8 / 12 / 20 ボタン | 4 | |
| ALL | ON / OFF | OFF | 全ボタン押しモード。Ratio を上書きする過激な効き |
| Mix | 0〜100 % | 100 % | パラレルコンプレッサーとして使うときは下げてください |
| Output | -24〜+24 dB | 0 dB | メイクアップ／トリム |
| ON/OFF | ON / OFF | ON | 約40msのクロスフェードで、バイパス中も回路は回り続けます |
| Preset | 下表の12種 | Init | 選んだときにだけ反映されます |

## プリセット（Preset）

Init / Vocal Presence / Vocal Aggressive / Drum Smash（ALL＋Mix 60%）/ Drum Room Punch / Bass Tighten / Acoustic Guitar / Electric Guitar Crunch / Snare Crack / Parallel Pop Vocal（Mix 50%）/ Limiter Wall / Gentle Levelling の12種です。Preset を選んだ後は各ノブは自由に動かせます。プロジェクトを読み込んだときに保存されていたノブ位置がプリセットで上書きされることはありません。

## ユーザープリセット

- Preset メニューの下の方に **「User: ○○」** として表示されます
- 保存：Preset メニューの **「Save Current as User Preset...」** から名前を入力（同名は上書き確認）
- 削除：Preset メニューの **「Delete User Preset...」** から選択（確認あり）
- 保存先はユーザーフォルダ内の `keiso/ReviComp 76/User Presets/`（JSONファイル）で、DAWを閉じても残ります

## A/B 比較

Preset コンボの右にある **A / B ボタン**で切り替えます（選択中の方が光ります）。

- 編集中の設定は今いる側のスロットに**自動で保持**されます。Bに切り替えると最初はAと同じ設定から始まります
- AとBの間にある **→ ボタン**で A の内容を B へコピーできます。コピーしても選択中のスロットは切り替わらず、今鳴っている設定も変わりません
- A/B の中身は DAW のプロジェクト保存にも一緒に残ります

## ライセンス（Licence）

Copyright (C) 2026 keiso

本プロジェクトは **GNU Affero General Public License v3.0（AGPL-3.0）** の下で公開されています。全文はリポジトリ直下の `LICENSE` ファイルをご覧ください。

- 本プロジェクトは JUCE 8 を使用しており、その利用形態は JUCE の AGPLv3 オープンソースライセンスです。
- 本プラグインに対応するソースコード（Corresponding Source）は、このリポジトリそのものです。

## ビルドの仕組み

このプロジェクトを GitHub に置くと、`.github/workflows/build-mac.yml` により GitHub の Mac（macos-15-intel ランナー、ユニバーサルバイナリ）が自動でビルドします。JUCE 本体はビルド時に自動でダウンロードされます。ワークフローには、ビルド後に `vtool` で最低 macOS バージョン（minos）を Intel／Apple Silicon 別に確認し、読めなかった場合（空欄・解析不能）も含めて上限（Intel 10.13／Apple Silicon 11.0）を超えたら失敗させるステップが含まれています。

## 手順

### 1. Actions でビルドを実行する

- ファイルをアップロード（main ブランチへの push）すると自動でビルドが始まります
- 手動実行は、リポジトリの **Actions** タブ →「Build macOS plugin」→「Run workflow」

### 2. 成果物をダウンロードする

1. Actions タブで完了した実行（run）を開きます
2. ページ下部の **Artifacts** から `ReviComp76-macOS` をダウンロードします（要GitHubログイン）
3. zip を展開すると、中に次の2つが入っています
   - `ReviComp 76.vst3`
   - `ReviComp 76.component`

### 3. Mac にインストールする

| ファイル | コピー先 |
|---|---|
| `ReviComp 76.vst3` | `~/Library/Audio/Plug-Ins/VST3/` |
| `ReviComp 76.component` | `~/Library/Audio/Plug-Ins/Components/` |

すでに古い版が入っている場合は、先に古い版を削除してからコピーしてください。

### 4. 隔離属性を外す（未署名ビルドのため必要）

```sh
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"ReviComp 76.vst3"
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/"ReviComp 76.component"
```

### 5. DAW で確認する

1. Studio One などの DAW を起動します（起動時にスキャンされます）。すでに起動していた場合はプラグインの再スキャンを実行してください
2. エフェクト一覧に **ReviComp 76**（keiso 製）が表示されれば成功です
3. Input／Attack／Ratio／ALL の効き、GRメーター、ON/OFF でプチノイズが出ないかを確認してください

## プロジェクト構成

```
.
├── CMakeLists.txt            ビルド設定（JUCE 8.0.10 を自動取得、最低macOS 10.13）
├── LICENSE                   AGPL-3.0 全文
├── SPEC.md                   仕様書
├── Source/
│   ├── Comp76DSP.h             コンプレッサー本体の計算（閾値／レシオ／サチュレーション曲線）
│   ├── ParameterSnapshot.h     ユーザープリセット／A/B比較のスナップショット処理
│   ├── PluginProcessor.h/.cpp  パラメーター／プリセット／GR／オーバーサンプリング処理
│   └── PluginEditor.h/.cpp     画面（ノブ5個＋Ratioボタン＋ALL＋GRメーター＋Preset＋A/B＋バージョン表示）
├── Test/
│   └── TestMain.cpp            DSPサニティテスト（任意ビルド、製品には含まれません）
└── .github/workflows/
    └── build-mac.yml         GitHub Actions の自動ビルド設定（minos確認ステップ付き）
```

## 修正履歴

### v1.0.0（2026-12-03）初版
