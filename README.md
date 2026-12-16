# ISA FLIGHT CORE

Arma Reforger で本格的な固定翼機を飛ばすための MOD。

- スクリプトの 6 自由度フライトモデルで、機体ごとの性能を設定ファイルから再現する
- 実機に沿ったコックピット(スイッチ、MFD、HUD、始動手順)と兵装・センサーを備える
- 他の機体 MOD が共通の基盤として使えるフレームワークを目指す

## ライセンス

ISA Flight Core のうち、プロジェクトが権利を持つ独立した自作部分は、[Arma Public License（APL）](https://www.bohemia.net/en/licenses/arma-public-license) で利用できます。
第三者由来の部分には元の条件が適用されます。GPL-2.0 対象の表示処理を含む現行の MOD 全体を配布する場合は、[GPL-2.0](docs/licenses/GPL-2.0.txt) が適用されます。適用範囲は [LICENSE](LICENSE) を参照してください。

## 依存MOD

ISA Vehicle Core（`6D7A1B4D9EC018E2`）をWorkbenchのアドオン検索先に登録してください。ISA Naval Core は不要です。

## 同梱機と独立機体 MOD

F-16C Block 52 は独立した **ISA F-16C** MOD で提供します。機体を使うときは、Vehicle Core と Flight Core と一緒に読み込んでください。

## 開発に参加する方へ

機体MODを設定と素材だけで作れる範囲を広げるため、COREでは共通処理に加え、標準の計器・表示ページ・機体系統の動作・共用素材もPRで受け付けます。最初の利用機体が1機でも提案できます。新しい機体本体は独立MODとして配布してください。[PRの判断基準と具体例](CONTRIBUTING.md)

機体設定の例は[標準計器と後席表示](docs/Cockpit_Instruments.md)と[機体ごとの外部灯](docs/Exterior_Lights.md)を参照してください。
