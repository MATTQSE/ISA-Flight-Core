# ISA FLIGHT CORE

Arma Reforger 用の固定翼機フレームワーク。飛行はスクリプトの 6 自由度フライトモデルで計算し、
機体の性能は機体ごとの設定ファイル 1 つで決まる。

## 試し方

1. Workbench で `addon.gproj` を開く(入力設定を読ませるため、開き直しが必要なことがある)。
2. 滑走路のあるワールドに `Prefabs/Vehicles/Planes/ISA_FC_*.et` を地面の高さで置く。
3. Play して操縦席(機首の左)に乗る。

機体の見た目は仮の箱。ミサイル(AIM-9M / 9X、AIM-120C)にはモデルがある。
初回は Workbench で `Assets/Weapons/Ammo` の PNG と FBX を再インポートする。

## 同梱の設定(性能は概算)

TestJet / F16C / F15C / F14A(可変翼) / A10C(非 FBW) / Su30SM(推力偏向) / C17A(逆噴射・スポイラー)

## 操作

キーは日本語キーボードの刻印で書く。

| 操作 | キー | パッド |
|---|---|---|
| 機首上げ / 下げ | S / W | 左スティック |
| ロール | A / D | 左スティック |
| ヨー・前輪 | Q / E | ショルダー |
| スロットル | 左 Shift / 左 Ctrl | トリガー |
| ブレーキ | Space | |
| エンジン | Home | |
| 脚 | PageUp | |
| フラップ | PageDown | |
| エアブレーキ | B | |
| 駐機ブレーキ | N | |
| 画面の MFD・RWR パネルの表示 / 非表示(コックピット・外部視点とも) | Insert | |

離陸: MAIN PWR を入れて Home(JFS) → 回転 20 % でスロットルの握りをクリック(IDLE) → N で駐機ブレーキ解除 → スロットル全開 → 150〜175 kt で機首上げ。

### F-16 の始動(チェックリストどおり)

1. MAIN PWR を MAIN(ELEC SYS・SEC が点く)。FUEL MASTER ON、ENG FEED NORM、スロットル OFF、ENG CONT PRI。
2. JFS ON → RPM 20% 以上でスロットルの握りをクリック(IDLE)。20% 未満だとホットスタートで始動中止。
3. アイドル(RPM 約 68%)で ELEC SYS・SEC が消える。EPU は ON で作動、NORM では空中で発電機が落ちると自動で作動。

### 兵装とレーダー(F-16C)

| 操作 | キー |
|---|---|
| トリガー(機関砲、ミサイル) / 投下ボタン | 左クリック / X |
| A-A / A-G マスターモード | 1 / 2 |
| ドッグファイト / ミサイルオーバーライド | 3 / 4 |
| マスターアーム | 0 |
| フレア・チャフ(押し続けで連続) | 6 |
| 兵装の切替 | V |
| サブモード(A-A: ミサイル/機関砲、A-G: CCIP/CCRP/STRF) | ; |
| カーソル | I J K L |
| 指定(TMS 前) / 解除(TMS 後) | U / O |
| 次の目標(SAR では画像の撮り直し) | P |
| レーダーモード | Y |
| 方位幅 / バー数 | , / . |
| アンテナ仰角(上 / 下) | [ / @ |
| リアーム・給油画面(地上で停止中) | Delete |
| レーザー ARM(機内)/ 地上では双眼鏡を構えて押し続ける | End |
| センサー切り替え(レーダー → TGP → 兵装) | H |
| TGP スノープラウ | : |
| TGP スタンバイ | / |

- リアーム画面: 燃料、機銃弾と弾種、フレア・チャフ、各ステーションの兵装を設定して OK。
  `REARM / REFUEL ALL` で今の搭載のまま全部を満タンにする(OK で反映)。非武装の機体は燃料のみ。
- 兵装は空中でマスターアーム ARM のときだけ出る。レーダーは接地中は送信しない。
- レーダーモード: A-A は RWS → TWS → VSR → ACM 20 → ACM 60 → BORE、A-G は GM → SAR → GMT → SEA。
- SAR: GM でカーソルを機首から 10 度以上外した場所に置いて Y。画像ができたら IJKL で狙い、U で目標点にする。
- JDAM(GBU-38/31): A-G の CCRP で目標点を指定し、HUD に IN RNG が出たら X。
- AMRAAM の時間表示: HUD の右下に `A秒`(シーカー作動まで)→ `T秒`(命中まで)と、その時の目標距離 M / F。
  レーダー画面では撃った目標に尾が付き、作動後は点滅、命中 8 秒前から × が重なる。
- 複数目標への AMRAAM: TWS で U、発射、P で次の目標、発射。

### AGM-65 Maverick(A-G モードで V により選択)

| 型式 | 誘導 | 弾頭 |
|---|---|---|
| D / G | 赤外線画像(夜も可) | 57 kg / 136 kg |
| H / K | CCD(昼のみ) | 57 kg / 136 kg |
| E / L | レーザー(L は動く照射点を先読み) | 136 kg |

1. 右の画面にシーカー映像が出る。`;` で PRE(指定点へ向く)/ VIS / BORE。
2. IJKL で映像を動かし、`,` で拡大。U でロック、O で解除。
3. E / L は照射点を見つけると自動でロック。自分で照射するときは TGP で目標を捕らえ、レーザー(下記)を当てる。
4. `IN RNG` で X。撃った後は誘導不要(E / L は命中まで照射が必要)。

### AGM-88 HARM

| 型式 | 特徴 |
|---|---|
| C | 電波が止まると記憶した場所の近くへ(20〜70 m ずれる) |
| E (AARGM) | 位置を記憶し、近づくと自分のレーダーで目標を捕らえる |
| G (AARGM-ER) | E の誘導で射程が長い |

- HAS: 画面に電波源(S 捜索 / M SAM / A 対空砲)が出る。U か P で選び、`IN RNG` で X。
- POS: 地上レーダー画面で U により地点を指定し、X。その地点の近く(5 km)の電波源を狙う。
- 的にする電波源はミッションに `Prefabs/Radar/ISA_FC_Radar_*.et` を置く。ミサイルが近づくと電波を切ることがある。
  他の物体にも `ISA_FC_EmitterComponent`(要 RplComponent)を付ければ電波源になる。

### ターゲティングポッド AN/AAQ-33(5R に搭載)

H で TGP を選ぶと右の画面がポッドになり、下のキーがポッドに効く(白い枠が出ている画面が操作対象)。

| 操作 | キー |
|---|---|
| 向きを動かす | I J K L |
| ポイントトラック(物がなければエリア) | U |
| 解除して指定点へ追従 / もう一度で指定を消す | O |
| エリアトラック(短く)/ イナーシャルトラック(0.5 秒以上) | P |
| WHOT → BHOT → TV | Y |
| 視野切り替え / 素早く 2 回で XR | , |
| ズーム 1〜4 倍 | [ / @ |
| レーザースポット捜索(他人の照射を追う) | . |
| スノープラウ / スタンバイ | : / / |

- 起動に 60 秒(`NOT TIMED OUT` 表示)。実機は約 12 分で、`m_fStartTime` で変えられる。
- トラックした点が目標点になり、CCRP・JDAM・Maverick(PRE)に引き継がれる。
- レーザー: End で ARM(HUD に `L`)、A-G か NAV で左クリックを押している間だけ照射(`L` が点滅)。
  機銃(STRF)を選んでいる間は撃てない。ポッドがないと機体からは照射できない。
- 機体の上や後ろは死角(`M`)。追尾中に入るとイナーシャルになる。
- A-A モードではレーダーの目標かカーソルの方向を向き、U で航空機を追尾。TGP 選択中は AIM-9 がその目標を狙う。

## 機体を増やす

`Configs/Aircraft/*.conf` と `Prefabs/Vehicles/Planes/*.et` を複製して数値を変える。
各パラメータの意味は `Scripts/Game/ISA_FC_Data.c` の説明を参照。
座標は機体原点基準で +X 右、+Y 上、+Z 前。

同梱分は `tools/gen_configs.py` が書き出している(再実行すると手で直した内容は上書きされる)。

## ツール

```powershell
python -B tools/flight_sim.py F16C
```

ゲームを起動せずに離陸・最高速・旋回・着陸などを試す。フライトモデルを直すときは
`ISA_FC_FlightModel.c` と `flight_sim.py` の両方を直す。

`tools/gen_input.py` は入力設定を書き出す。

ミサイルのモデル(順に実行):

```powershell
python -B tools/gen_missile_assets.py
```

```powershell
& "D:/Program Files/Steam/steamapps/common/Blender/blender.exe" -b --factory-startup -P tools/gen_missile_model.py
```

## クレジット・ライセンス
- F-16C のコックピットは FlightGear F-16(https://github.com/NikolaiVChr/f16、GPL-2.0)の 3D コックピットを移植したもの。作者と変更点は `docs/FlightGear_F16_Cockpit.md`、ライセンス全文は `docs/licenses/` を参照。
