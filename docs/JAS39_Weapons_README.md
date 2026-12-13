# ISA Flight Core へのグリペン兵装の追加

JAS 39 グリペンMOD（A/C）の兵装を、コアに移すための追加ファイルです。
**コアの既存ファイルは1つも変更していません。** 新しいファイルを足すだけです。

## 入れ方

1. このZIPの `Assets` `Configs` `Prefabs` の3フォルダを、コアのアドオンフォルダ（`addon.gproj` がある場所）にそのまま重ねてコピーします。
   既存ファイルとは名前が重ならないので、上書きは起きません。
2. Workbenchでコアを開きます。変換済みの `.xob` と `.edds` も同梱しているので、通常は再インポートはいりません。
   増槽（`Assets/Weapons/Tanks/TK1100/JAS39A_Tank1100.fbx`）だけはフォルダを移動しています。もし警告が出たら、そのFBXを右クリックして Reimport してください。
3. いつも通り、ワークショップにコアを更新して公開します。

## 追加したもの

| 種類 | 場所 |
|---|---|
| 兵装リスト（グリペン専用） | `Configs/Weapons/ISA_FC_JAS39_Weapons.conf` |
| ミサイル・ポッドのモデルとプレハブ | `Assets/Weapons/Ammo/` と `Prefabs/Weapons/Ammo/` の下の `RB98` `RB101` `RB15F` `BK90` `LITENING` |
| 発射レール・爆弾用の吊り具 | `Assets/Weapons/Racks/JAS39_Rail/`、`Prefabs/Weapons/Racks/`（`ISA_FC_JAS39_Rail.et` と `ISA_FC_JAS39_Lugs.et`） |
| 1100L増槽 | `Assets/Weapons/Tanks/TK1100/`、`Prefabs/Weapons/Tanks/` |

兵装リストに入っているのは、Rb 74 / 98 / 99 / 101、Rb 75 / 75T、Rb 15F、Bk 90、Mk-82、GBU-12、Litening III、1100L増槽、27mm弾（FAP / HE）です。
Rb 74、Rb 99、Rb 75、Mk-82、GBU-12 は、コアにあるモデル（AIM-9M、AIM-120C、AGM-65、Mk-82、GBU-12）をそのまま使っています。

GUIDはすべて `5A39C0DE` で始まります。コアの `6C2F1A7E` とは重なりません。

## 共通の兵装リスト（ISA_FC_Weapons.conf）に混ぜなかった理由

機関砲の弾（`m_aAmmo`）は、兵装リスト1つにつき1組で、どの機体でも全部が選べる作りになっています。
共通リストに混ぜると、F-16でグリペンの27mm弾が、グリペンでF-16の20mm弾が選べてしまいます。
そのため、スクリプトには触らず、グリペン専用のリストとして分けました。

ほかの機体でこれらの兵装を使いたくなった場合は、その機体の兵装リストに該当する項目をコピーしてください。プレハブとモデルはコアにあるので、そのまま使えます。

## グリペンMOD側について

- グリペンMODは `{5A39C0DE00000D02}Configs/Weapons/ISA_FC_JAS39_Weapons.conf` を参照します。
- **このファイルを入れたコアがないと、グリペンの兵装は出ません。**
- サーバーには、コアの更新とグリペンMODの更新を**同時に**反映してください。
- 古いグリペンMOD（兵装入り）と新しいコアを一緒に読み込むと、同じGUIDが重なってエラーになります。グリペンMODも必ず新しい版に更新してください。

## 参考: コアの照明処理について

スイッチが設定されていない機体（F-14、F-15、Su-30 など）では、`ISA_FC_PilotController.Lighting()` の257行目付近で NULL エラーになります。
いまはグリペンMOD側でこの処理を差し替えて回避しています。
コアの `Lighting()` の最初に `if (!m_Switches) return;` 相当の確認を入れてもらえれば、グリペン側の差し替えは不要になります。
