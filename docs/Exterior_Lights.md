# 機体ごとの外部灯

機体設定の直下に `m_aLights` を指定すると、記載した灯火だけを生成します。省略時と空配列では従来の配置を使用します。灯火のための機体別スクリプトは不要です。

```text
m_aLights {
 ISA_FC_LampData "{0000000000000001}" {
  m_sKind "NAV_RED"
  m_vPosition -4 1.5 0
  m_vColor 1 0.03 0.02
  m_fRadius 6
  m_fIntensity 4
 }
}
```

子要素には機体内で一意の ID を指定します。`m_vPosition` は機体ローカル座標、`m_fRadius` は到達距離（m）、`m_fIntensity` は強度です。

- `NAV_RED`、`NAV_GREEN`、`NAV_WHITE`、`FORMATION` は複数配置できます。種類で発光部の素材、`m_vColor` で周囲を照らす光の RGB を指定します。
- `BEACON` は1個まで指定でき、CORE が点滅を制御します。
- `LANDING`、`TAXI` は各1個までのスポットライトです。`m_vDirection` で照射方向、`m_fCone` で角度（度）を指定します。脚が下がりきると点灯できます。

確認時はこの例のように一部の灯火だけを設定した機体でも、点灯・消灯・機体削除を試してください。
