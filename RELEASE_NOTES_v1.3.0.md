# Sonic Refiner v1.3.0 — Release Notes

## English

### Added: headphone Crossfeed
- Adjustable stereo-only **Crossfeed (0–100)** with default **0 (OFF)**, for reducing extreme left/right isolation on headphones.
- A center-preserving stereo-difference processing stage between Width and Ambience, using an approximately 700 Hz low-pass filter and 0.25 ms delay with smoothed mixing.
- 19th built-in preset **Adaptive Headphone Natural Imaging** / **適応型ヘッドホン自然定位**: Depth 100, Clarity 100, Width 0, Ambience 20, Reverb 0, Crossfeed **50**, Master Strength 100, Output Gain 0.0 dB, Auto Headroom ON, Level-Matched Bypass ON, Sonic Refiner ON and ATB ON.
- The Crossfeed strength of 50 was selected following headphone listening comparisons with strengths 0, 35 and 65. Individual listening preferences may vary.
- Crossfeed is included in user presets, Preset Manager preview and A/B comparison.

### Formats and compatibility
- New DSP preset write format: **version 11**, and user preset write format: **SRP6**.
- DSP preset versions 1–10 and user preset formats SRP1–SRP5 remain readable; legacy entries without Crossfeed load with **0 (OFF)**.
- The V1 outer `.srpbackup` header remains unchanged; old backups remain restorable.
- The existing 18 built-in presets retain their names, order, values and Crossfeed OFF state.
- Existing Depth/Clarity/ATB, Auto Headroom, Width, Ambience, Reverb/tail, A/B and Processing Monitor behavior remains unchanged from v1.2.1, except for integration of the new Crossfeed setting with presets/A/B.

### Important note
- **Downgrade warning:** Version 11 DSP settings and SRP6 presets saved by v1.3.0 cannot be read by v1.2.1. Keep your pre-upgrade foobar2000 configuration and older `.srpbackup` backup.
- Crossfeed is not personalized HRTF processing and does not guarantee that sound will be perceived outside or in front of the head.
- Build on Windows and check the formal component before public release.

---

## 日本語

### 追加：ヘッドホン用Crossfeed
- ステレオ用の**Crossfeed（0～100）** を追加。初期値は **0（OFF）**。ヘッドホン特有の極端な左右分離を軽減します。
- WidthとAmbienceの間に、中央成分を維持する左右差分方式の処理を追加。約700 Hzのローパス、約0.25ミリ秒の遅延、滑らかな混合量の追従を使用します。
- 19番目の内蔵プリセット **「適応型ヘッドホン自然定位 / Adaptive Headphone Natural Imaging」** を追加。Depth 100、Clarity 100、Width 0、Ambience 20、Reverb 0、Crossfeed **50**、Master Strength 100、Output Gain 0.0 dB、Auto Headroom ON、Level-Matched Bypass ON、Sonic Refiner ON、ATB ON。
- Crossfeed 50はユーザーのヘッドホン試聴で0・35・65と比較した結果を踏まえた初期値です。最適値には個人差があります。
- Crossfeedの値を任意プリセット・Preset Managerのプレビュー・A/B比較に統合しました。

### 保存形式と互換性
- DSP設定の書込形式を **version 11**、任意プリセットを **SRP6** へ更新。
- 旧DSP version 1～10とSRP1～SRP5は読み込み可能。Crossfeed項目のない旧形式は **0（OFF）** として読み込みます。
- `.srpbackup` の外側ヘッダーV1は変更せず、旧バックアップを復元可能にしています。
- 既存18個の内蔵プリセットの名称・順序・設定値は変更せず、CrossfeedはOFFです。
- 既存のDepth/Clarity/ATB、Auto Headroom、Width、Ambience、Reverb／tail、A/B、Processing Monitorの動作を維持し、プリセット・A/Bへ新Crossfeed項目を統合しています。

### 注意
- **旧版へ戻す場合の注意：** v1.3.0で保存したDSP version 11とSRP6はv1.2.1では読み込めません。更新前のfoobar2000設定と旧`.srpbackup`を保管してください。
- Crossfeedは個人別HRTFではなく、頭外定位や前方定位を保証するものではありません。
- 正式版のWindowsビルド・component検証を行ってから公開してください。
