# Sonic Refiner v1.6.0 Release Notes

## Adaptive Tone Balance stability
- Adds staged additive startup correction for Auto Low and Auto High. Each valid 1-second analysis window can add up to +4.0 dB when the existing shortage condition is met, starting from 0 dB.
- After the six-window stability gate, Auto Low and Auto High independently use the median of their latest three candidate correction values.
- Requires two consecutive valid 1-second analysis windows below the 0.40 shortage-release threshold before clearing a target to 0 dB.
- The 0.40-0.70 hysteresis range holds the current target and resets the release counter.
- Actual gain movement remains 8.0 dB/s upward and 1.0 dB/s downward.

## UI title correction
- Corrects the Settings title to `Sonic Refiner - 1.6.0`.
- Corrects the Preset Manager title to `Sonic Refiner - Preset Manager - 1.6.0`.
- Aligns resource captions, runtime window titles and component identity.

## Compatibility and preserved behavior
- Preserves the 19 built-in presets and their values.
- Preserves DSP preset version 11, user-preset SRP6, SRP1-SRP5 readers, DSP preset versions 1-10 readers and the `.srpbackup` V1 outer header.
- No changes to analysis frequency bands, analysis formulas, Master Strength, input signal gate, warm-start, seek / track-change reset, 0.18-second reset transition, or other unrelated DSP processing.

## Validation
- v1.6.0-dev.2 startup behavior was built, installed and auditioned by the user; the previous startup overshoot was reported as greatly reduced.
- v1.6.0-dev.3 target-stability changes were built, SHA-256 verified, installed and auditioned across multiple tracks. The user reported reduced Auto High / Auto Low oscillation and no major issues in the playback controls tested.
- v1.6.0-dev.4 Settings and Preset Manager titles were confirmed on the user's foobar2000 installation.
- The formal v1.6.0 Windows Release / x64 component was built from the corrected formal source package.
- The formal component SHA-256 was independently verified with PowerShell `Get-FileHash -Algorithm SHA256`:

  `dcc0d41628ee027760fc733d06f89d472715877dadf06b800d9de512af4ab164`

- The formal component was installed in foobar2000. Components reported `1.6.0`; Settings and Preset Manager titles both displayed `1.6.0`.
- The user completed a playback smoke test on the formal v1.6.0 component and reported no issues.

---

# Sonic Refiner v1.6.0 リリースノート

## 適応型音色補正の安定化
- Auto Low / Auto Highは0 dBから開始し、不足が確認された有効な1秒分析ごとに最大+4.0 dBずつ補正目標を加算します。
- 6有効窓の安定判定後は、低域・高域それぞれ直近3回分の補正候補値の中央値を使用します。
- 不足率0.40未満が有効な1秒分析で2回連続するまで、補正目標を0 dBへ解除しません。
- 不足率0.40～0.70では現在の補正目標を保持し、解除カウンターをリセットします。
- 実際の補正上昇速度8.0 dB/秒、下降速度1.0 dB/秒は維持します。

## UIタイトル表示の修正
- 設定画面のタイトルを `Sonic Refiner - 1.6.0` に修正。
- プリセットマネージャーのタイトルを `Sonic Refiner - Preset Manager - 1.6.0` に修正。
- リソース側のCAPTION、実行時タイトル、コンポーネント識別情報を統一。

## 互換性と維持した仕様
- 内蔵プリセット19種類と各設定値を維持。
- DSP preset version 11、任意プリセットSRP6、SRP1～SRP5、DSP preset versions 1～10の読み込み、`.srpbackup`のV1外側ヘッダーを維持。
- 分析周波数帯・分析式、Master Strength、入力信号ゲート、warm-start、シーク／曲変更時のリセット、0.18秒のリセット遷移、その他のDSP処理は変更していません。

## 検証
- v1.6.0-dev.2の起動時動作は、ユーザー側でビルド・導入・試聴済み。従来の起動時の過剰な立ち上がりが大幅に改善したとの報告を受けています。
- v1.6.0-dev.3の補正目標安定化は、ユーザー側でビルド・SHA-256照合・導入・複数曲での試聴済み。Auto High / Auto Lowの揺れが減り、確認した再生操作でも大きな問題は報告されていません。
- v1.6.0-dev.4の設定画面とPreset Managerのタイトル表示をユーザー環境で確認済み。
- 正式版v1.6.0を修正版正式ソースからWindows Release / x64でビルドしました。
- 正式版コンポーネントのSHA-256をPowerShellの `Get-FileHash -Algorithm SHA256` で独立照合済み：

  `dcc0d41628ee027760fc733d06f89d472715877dadf06b800d9de512af4ab164`

- 正式版をfoobar2000へインストールし、Componentsで`1.6.0`を確認。設定画面とPreset Managerのタイトルも両方`1.6.0`と表示されました。
- 正式版v1.6.0で再生スモークテストを行い、問題なしとの報告を受けています。
