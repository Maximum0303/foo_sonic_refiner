# Sonic Refiner v1.7.0 Quick Start

> Current formal release: v1.7.0. Its global Adaptive Tone Balance Bass / Treble boost sliders are shared across presets, start at +2.0 dB, and can be adjusted independently from 0.0 to +6.0 dB in 0.1 dB steps. The amounts are always added while Adaptive Tone Balance and the corresponding Depth / Clarity band are enabled, even when analysis requests no correction. A band with a 0 limit remains disabled.
> The staged additive startup correction from dev.2 remains: during startup, a confirmed shortage adds up to 4.0 dB to the target per valid 1-second analysis window. After six valid windows, each band uses a three-candidate median and requires two consecutive low-shortage windows before releasing its target. Actual gain movement remains 8.0 dB/s upward and 1.0 dB/s downward.
>
> v1.4.0 added [NORMAL] / [ADAPTIVE] category labels to the 19 built-in presets (Japanese: [通常] / [適応型]); this was a UI-only change.
>
> v1.2.0 adds **Adaptive Bass Emphasis / 適応型低域強調** and **Adaptive Treble Emphasis / 適応型高域強調**. These are built-in preset additions only; ATB/DSP algorithms and compatibility formats are unchanged.

## English

### 1. Add the DSP

```text
Sonic Refiner
→ R128 Real-time Loudness Normalizer: Natural -18
→ Output
```

**Natural -18** is the recommended R128 starting point for normal music listening.

Standard R128 normalization presets:
- Natural -18
- Power Boost -14
- Relaxed -23
- Night Safe -22

Additional mastering presets:
- Modern Boost -9
- 1-Band Adaptive -10
- 3-Band Adaptive -10

The additional mastering presets also affect tone and dynamics. If preserving Sonic Refiner's tone, soundstage, and Reverb is the priority, start with one of the four standard normalization presets.

### 2. Select a language

Use the language selector at the top of the settings window:

- **Automatic (Windows)**
- **Japanese**
- **English**

Automatic follows the Windows UI language. Manual Japanese / English selections override Automatic. The display changes immediately without changing audio settings.

### 3. Open the Processing Monitor (optional)

From the Playback menu, choose **Sonic Refiner Processing Monitor**. The compact window can stay open while the normal settings dialog is closed.

It shows:
- Auto Low
- Auto High
- AutoHeadroom (Auto Headroom attenuation)
- Level Match attenuation

The display refreshes every 100 ms. Right-click the monitor and choose **How to read the monitor...** for a description of the four values, bars and states. The same menu also toggles **Always on Top** and **Minimize with foobar2000**. The minimize option is ON by default; turn it OFF to keep the monitor visible while the foobar2000 main window is minimized. Open/closed state, window position, topmost state and the minimize option are restored on the next foobar2000 launch.

### 4. Choose a starting preset

- **Standard**: fixed Depth / Clarity processing
- **Adaptive Standard**: ATB enabled with full Low / High correction allowance
- **Adaptive Bass Boost / Treble Boost / Bass & Treble Boost**: tone-focused adaptive correction
- **Adaptive Hall / Arena / Dome / Open Air**: venue-style soundstage and Reverb

The v1.7.0 release has 22 built-in presets. `Custom` is a UI state, not a 23rd preset.

### 5. Adjust

- More bass/body: Depth
- More vocal/instrument definition: Clarity
- Wider stereo image: Width
- More early-reflection space: Ambience
- Longer late decay / tail: Reverb
- Automatic source-dependent low/high correction: Adaptive Tone Balance
- Always-on adaptive bass / treble amount: Global Bass Boost / Treble Boost (0.0 to +6.0 dB)
- Overall enhancement amount: Master Strength

With ATB On, Depth and Clarity are automatic-correction limits rather than fixed boosts. 100% is a maximum permission, not a constant +15 dB boost. The global Bass / Treble amounts are added while their corresponding band limit is nonzero, even when analysis requests 0 dB.

### 6. Preset Manager

Use **Preset Manager...** for Search, preview, Apply, New from Current, Update from Current, Duplicate, Rename, Delete, Backup, Restore, and reordering.

User presets are saved in **SRP6**. Up to 20 user presets can be stored.

### 7. Backup and compatibility

- Backup extension: `.srpbackup`
- Current user-preset format: SRP6
- Current DSP preset format: `preset_version 11`
- SRP1-SRP5 and DSP preset versions 1-10 remain readable
- Older formats without Reverb load with Reverb = 0; without Crossfeed load with Crossfeed = 0

Auto Headroom Protection is lightweight protection, not a True Peak limiter. Final loudness and True Peak management remain the downstream R128 component's responsibility.

---

## 日本語

> 正式版はv1.6.0です。Auto Low / Auto Highの起動時補正と通常再生中の補正目標の安定化を含み、設定画面とプリセットマネージャーのタイトル表示も統一しています。

### 1. DSPを追加

```text
Sonic Refiner
→ R128 Real-time Loudness Normalizer「ナチュラル -18」
→ Output
```

通常の音楽鑑賞では、R128側は **「ナチュラル -18」** を基本推奨とします。

R128の標準ノーマライズ：
- ナチュラル -18
- パワーブースト -14
- リラックス -23
- ナイトセーフ -22

追加マスタリング処理：
- モダンブースト -9
- 1バンド・アダプティブ -10
- 3バンド・アダプティブ -10

追加3種は音量だけでなく音色・ダイナミクスにも影響します。Sonic Refinerの音色・音場・Reverbをなるべくそのまま生かしたい場合は、まず標準4種から選びます。

### 2. 表示言語を選択

設定画面上部で次から選択します。

- **自動（Windows）**
- **日本語**
- **English**

自動ではWindows UI言語に合わせます。日本語／Englishを手動選択した場合は手動指定を優先します。表示はその場で切り替わり、音質設定は変わりません。

### 3. 補正モニターを開く（任意）

Playbackメニューから **Sonic Refiner 補正モニター** を選びます。通常の設定画面を閉じたまま、小窓だけを常時表示できます。

表示項目：
- 低域補正（Auto Low）
- 高域補正（Auto High）
- 自動ヘッドルーム減衰
- レベル一致減衰

表示は100 ms間隔で更新します。小窓を右クリックすると **常に手前に表示** と **foobar2000と一緒に最小化** を切り替えられます。最小化設定は初期値オンで、オフにするとfoobar2000本体を最小化してもモニターを画面に残せます。開閉状態・ウィンドウ位置・最前面設定・最小化設定は次回起動時に復元されます。

### 4. 最初のプリセット

- **標準**：固定Depth / Clarity処理
- **適応型標準**：ATBを有効にし、低域／高域自動補正の許容量を最大化
- **適応型ベースブースト／トレブルブースト／ベース＆トレブルブースト**：音色補正に特化
- **適応型ホール／アリーナ／ドーム／野外**：会場風の音場とReverb

v1.7.0では内蔵プリセットは22種類です。「カスタム」はUI状態であり23番目のプリセットではありません。新規3種類は適応型のトーン補正に特化しています。

### 5. 調整

- 低音・厚み：Depth
- ボーカルや楽器の輪郭：Clarity
- 左右の広がり：Width
- 初期反射・近い空間感：Ambience
- 長い残響・余韻：Reverb
- 音源ごとの低域／高域自動補正：適応型音色補正
- 適応型ON時の常時上乗せ量：共通Bass Boost / Treble Boost（各0.0～+6.0 dB）
- 全体の補正量：Master Strength

ATB ON時はDepth／Clarityが自動補正の上限になります。100%は最大許容量であり、常時+15 dBではありません。共通Bass／Treble Boostは該当帯域のDepth／Clarityが0より大きい間、解析結果が0 dBでも常時加算されます。

### 6. Preset Manager

**プリセット管理...** から、Search、プレビュー、Apply、New from Current、Update from Current、Duplicate、Rename、Delete、Backup、Restore、並び替えを利用できます。

任意プリセットの現行形式は **SRP6**、最大20件です。

### 7. バックアップと互換性

- バックアップ拡張子：`.srpbackup`
- 任意プリセット現行形式：SRP6
- DSP preset現行形式：`preset_version 11`
- SRP1～SRP5、DSP preset version 1～10も引き続き読込可能
- Reverb項目のない旧プリセットはReverb 0、Crossfeed項目のない旧形式はCrossfeed 0として読み込み

自動ヘッドルーム保護は軽量な保護で、True Peakリミッターではありません。最終ラウドネスとTrue Peak管理は後段R128が担当します。

## Direct settings access / 設定画面の直接起動

After installation, use **Playback → Sonic Refiner Settings...** or assign the same command in **Preferences → Keyboard Shortcuts**.

インストール後は **Playback → Sonic Refiner の設定...** から直接開けます。同じコマンドには **Preferences → Keyboard Shortcuts** から任意のキーを割り当てられます。


## Headphone imaging (v1.3.0)

Crossfeed 0 = OFF. For the new **Adaptive Headphone Natural Imaging** preset,
Crossfeed starts at **50**, Width 0, Ambience 20, Reverb 0, and ATB is ON.
Listen at a comfortable volume. Crossfeed can reduce extreme left/right isolation;
it does not guarantee sound in front of the head.

**注意 / Note:** 新しいSRP6 / version 11で保存したデータは旧v1.2.1では読み込めません。 / New SRP6 / version 11 data cannot be read by older v1.2.1.
