# 第122回 CRC16・CRC32の累積計測と自動統合

PCEの変更を採用した[第122回確定版](https://github.com/fakkuyuu/cartreaderPC/commit/14b84387abb79568582bcab2937303b114975185)を共通親とする。確定値は `hw3-flash-off` でFlash 192,882 B、静的RAM 5,098 B。[第122回計測](https://github.com/fakkuyuu/cartreaderPC/actions/runs/46823740537)

| 対象 | 実装 | 旧基準での単独実測（Flash / 静的RAM） | 今回の独立コミット |
|---|---|---|---|
| PC通信 CRC16 | 2つの16要素テーブルを使う1バイトの更新処理を1関数にまとめる | −750 B / ±0 B | [87b934723a431d4cbe3e7b585f76265cd2585031](https://github.com/fakkuyuu/cartreaderPC/commit/87b934723a431d4cbe3e7b585f76265cd2585031) |
| ROM CRC32 | 共通更新処理とN64読み出しが下位7ビットの復元関数を共有する | −348 B / ±0 B | [5f1e4576665c2affc0d3f47ffeaa2c9525b178c7](https://github.com/fakkuyuu/cartreaderPC/commit/5f1e4576665c2affc0d3f47ffeaa2c9525b178c7) |

前の比較の基準はFlash 192,946 B、静的RAM 5,098 B。今回はPCE変更後の呼び出し関係で各案と累積版を再計測する。最終削減量は累積版の実測で確定する。[比較Run](https://github.com/fakkuyuu/cartreaderPC/actions/runs/46836539671)

2案を適用したソースでPC回帰テスト164件に合格。ホスト上ではCRC16の全65,536状態と256入力値の組み合わせで元実装と一致。CRC32は2 MiBを使い、512 Bブロック単位の更新とN64の1バイト単位の更新で元実装と一致した。実機での2M転送速度は未確認。

計測依頼は既存の採用規則とCIを使用する。Flash・静的RAMの両方が増えず一方が減る場合、またはFlash増加が32 B以下で静的RAMがその2倍以上減る場合に採用する。
