# 第122回 CRC実装の比較計測

共通親は[第122回開始版](https://github.com/fakkuyuu/cartreaderPC/commit/e55c67cb6c01ece7df7bea2aed5478cf5f0473df)。HW3 FLASH OFFの実測はFlash 192,946 B、静的RAM 5,098 B。元の候補と条件をそろえ、同じソースから各変更だけを独立計測する。自動統合は無効。

| 対象 | 第122回の単独結果 | 今回の変更 | 独立コミット |
|---|---|---|---|
| PC通信CRC16 | Flash +268 B、RAM ±0 B | 同じ2表を使い、CRC更新全体を1関数に集約 | [`24e9141e2b73a4c5b4fe63f98a143116193f7720`](https://github.com/fakkuyuu/cartreaderPC/commit/24e9141e2b73a4c5b4fe63f98a143116193f7720) |
| ROM CRC32 | N64の旧表参照でコンパイル失敗、サイズ未測定 | 共通マクロとN64が同じ下位7ビット復元関数を呼ぶ | [`17783c9e4f08118bf7de802896bfeb52e33e5092`](https://github.com/fakkuyuu/cartreaderPC/commit/17783c9e4f08118bf7de802896bfeb52e33e5092) |

CRC32の対照として、同じ親の既存[参照修正版](https://github.com/fakkuyuu/cartreaderPC/commit/c133018fa8fa3ac01bbaaf5046fb49aebdf3673e)も変更せず計測する。元のCRC32候補とのソース差はN64の表参照修正だけ。ビルド修正のみの版と、共有関数版を直接比較できる。

候補ごとに実測Flash・静的RAMと共通親との差を報告する。CRC16は前回の+268 Bとの差も算出できる。CRC32は共通親との比較のみ可能。PCEの既採用−64 Bは独立差分に含めない。

ホスト比較はCRC16の65,536状態 × 256入力、CRC32の2 MiB（512 B単位の更新とN64の1バイト更新）で元実装と一致。AVRでのFlashと静的RAMは今回のActions、2M転送速度は実機確認が必要。

[元の計測Run](https://github.com/fakkuyuu/cartreaderPC/actions/runs/46823740537)
