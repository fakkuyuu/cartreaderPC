# 第40段階 独立ビルド結果

第39段階確定版 `8e2d3dbe5bd9956bad2edede8d400a0b6de7ea8f` を基準に、第40段階の計測用コミット `10f6ff91f0bb4586d0ab72cd9aead374152167a2` が参照する16候補を1件ずつビルドした。
各候補は同じ基準から分岐した1コミット。以下の差分は全て独立計測のため、累積採用時の容量は再ビルドして確認する。

- 基準の再現値は **Flash 193,984 B / 静的RAM 4,934 B**。
- Windows Portable V15.5、AVR GCC 15.2.0、SdFat 2.3.0、Mega 2560 / HW3。第39段階と同じ機種構成・FAST設定、`SPI_DRIVER_SELECT=3`、`OPTION_VERBOSE_PROFILE=0`、リンク時 `--relax`。
- Flash は ELF の `.text + .data`、静的RAMは `.data + .bss + .noinit`。基準と各候補の ELF・リンクマップ・全文逆アセンブルは計測機の `output4/phase40-measurements/independent/` に保存。
- PCの送信ループ、PCツールのソース、`Config.h` は全候補で基準から差分なし。SD Auto・BootDump は従来の `7e24922c` EXE。保存済みEXEのSHA-256は `3C5AB548719C5CA6B4D0C6FC0C6FE5A99F7DBDAA05ED415F2BFED79B5B50BFE2`。

## 容量と候補 SHA

| 候補 | Flash | ΔFlash | 静的RAM | ΔRAM | 逆アセンブル比較 |
| --- | ---: | ---: | ---: | ---: | --- |
| [01-nes-hex-validity](https://github.com/fakkuyuu/cartreaderPC/commit/77bb332280d99df9b82337025609e22747dfdd13) | 193,986 | +2 | 4,934 | +0 | [比較](01-nes-hex-validity/comparison.md) ・ [命令差分](01-nes-hex-validity/comparison.asm.diff) |
| [02-core-hex-zero](https://github.com/fakkuyuu/cartreaderPC/commit/a31c3cd7fc30ba538dcb727b50b66c49d4c3e035) | 193,942 | -42 | 4,934 | +0 | [比較](02-core-hex-zero/comparison.md) ・ [命令差分](02-core-hex-zero/comparison.asm.diff) |
| [03-nes-byte-stride](https://github.com/fakkuyuu/cartreaderPC/commit/f18db98bf941d1d5aaa1071bcfdb00a452ffab2e) | 193,982 | -2 | 4,934 | +0 | [比較](03-nes-byte-stride/comparison.md) ・ [命令差分](03-nes-byte-stride/comparison.asm.diff) |
| [04-nes-ram-menu-value](https://github.com/fakkuyuu/cartreaderPC/commit/3a976747c2dd1db45478dd879f519769838ec838) | 193,966 | -18 | 4,934 | +0 | [比較](04-nes-ram-menu-value/comparison.md) ・ [命令差分](04-nes-ram-menu-value/comparison.asm.diff) |
| [05-nes-mmc6-signature](https://github.com/fakkuyuu/cartreaderPC/commit/bf3023ad62d9721f1d6c00fad395c9fcc23313be) | 193,984 | +0 | 4,934 | +0 | [比較](05-nes-mmc6-signature/comparison.md) ・ [命令差分](05-nes-mmc6-signature/comparison.asm.diff) |
| [06-gb-mapper-byte-range](https://github.com/fakkuyuu/cartreaderPC/commit/2fa077de298df65a78294ba9f6f5fd57f236bf6c) | 193,968 | -16 | 4,934 | +0 | [比較](06-gb-mapper-byte-range/comparison.md) ・ [命令差分](06-gb-mapper-byte-range/comparison.asm.diff) |
| [07-gb-header-offset](https://github.com/fakkuyuu/cartreaderPC/commit/a150182452d6b7976eff31377832a3df9f47f36a) | 193,984 | +0 | 4,934 | +0 | [比較](07-gb-header-offset/comparison.md) ・ [命令差分](07-gb-header-offset/comparison.asm.diff) |
| [08-gba-header-word-index](https://github.com/fakkuyuu/cartreaderPC/commit/e48501337f9457bc06678ffcbf9fcddc28b839c1) | 193,984 | +0 | 4,934 | +0 | [比較](08-gba-header-word-index/comparison.md) ・ [命令差分](08-gba-header-word-index/comparison.asm.diff) |
| [09-snes-db-line-cycle](https://github.com/fakkuyuu/cartreaderPC/commit/0a298432f2ddadd62e4e2f9440b6c80d1fd1ed73) | 193,970 | -14 | 4,934 | +0 | [比較](09-snes-db-line-cycle/comparison.md) ・ [命令差分](09-snes-db-line-cycle/comparison.asm.diff) |
| [10-md-size-unit-compare](https://github.com/fakkuyuu/cartreaderPC/commit/55b15fa54b3bbcd715552ae230247b146a3bebed) | 193,990 | +6 | 4,934 | +0 | [比較](10-md-size-unit-compare/comparison.md) ・ [命令差分](10-md-size-unit-compare/comparison.asm.diff) |
| [11-md-manual-size](https://github.com/fakkuyuu/cartreaderPC/commit/7855cf71ad7c87206d6f046b2f737b43d83c077d) | 193,974 | -10 | 4,934 | +0 | [比較](11-md-manual-size/comparison.md) ・ [命令差分](11-md-manual-size/comparison.asm.diff) |
| [12-md-header-next-word](https://github.com/fakkuyuu/cartreaderPC/commit/12ad4af9950cda1b96ae5919d62617b988bdf62a) | 193,994 | +10 | 4,934 | +0 | [比較](12-md-header-next-word/comparison.md) ・ [命令差分](12-md-header-next-word/comparison.asm.diff) |
| [13-n64-fram-display](https://github.com/fakkuyuu/cartreaderPC/commit/3400d9e8efb2877ed97bd73338c67f69b6e38b14) | 193,994 | +10 | 4,934 | +0 | [比較](13-n64-fram-display/comparison.md) ・ [命令差分](13-n64-fram-display/comparison.asm.diff) |
| [14-pc-record-sentinel](https://github.com/fakkuyuu/cartreaderPC/commit/b0a1117cdf6ef890f44de711b1209593002addb8) | 193,964 | -20 | 4,934 | +0 | [比較](14-pc-record-sentinel/comparison.md) ・ [命令差分](14-pc-record-sentinel/comparison.asm.diff) |
| [15-pc-physical-root-join](https://github.com/fakkuyuu/cartreaderPC/commit/93a5a58b852d61a2d058b63b566b977f83b675bd) | 193,972 | -12 | 4,934 | +0 | [比較](15-pc-physical-root-join/comparison.md) ・ [命令差分](15-pc-physical-root-join/comparison.asm.diff) |
| [16-core-pow-two-negative](https://github.com/fakkuyuu/cartreaderPC/commit/c6e585a7fae1bcb8e412bb47554f4ddd594354bd) | 193,984 | +0 | 4,934 | +0 | [比較](16-core-pow-two-negative/comparison.md) ・ [命令差分](16-core-pow-two-negative/comparison.asm.diff) |

基準1構成と候補 16/16 構成のビルドが完了。

## 採否判断への申し送り

Flash削減かつ静的RAMが基準以下の候補は **8件**。
- `02-core-hex-zero` -42 B
- `14-pc-record-sentinel` -20 B
- `04-nes-ram-menu-value` -18 B
- `06-gb-mapper-byte-range` -16 B
- `09-snes-db-line-cycle` -14 B
- `15-pc-physical-root-join` -12 B
- `11-md-manual-size` -10 B
- `03-nes-byte-stride` -2 B

静的RAMだけ改善する候補や、Flash増と引き換えに静的RAMが減る候補はなし。

03のNESアドレスストライドは現行呼び出しの1/2が前提。06のGBマッパーは既存テーブル内の各範囲が下位バイト内に収まる。12のMDヘッダー読出しワード数は現行呼び出しで14/16/48。16の累乗は旧経路の符号付きオーバーフロー領域を含むため、旧版との全入力同値は前提にできない。

## 高速経路の確認

5機種のFlash/RAM版FASTCRCカーネル10本と共有リターン2本は、全候補で基準と同じ命令列だった。リンク配置によるアドレス差は比較時に正規化した。

[独立ビルド全件CSV](independent.csv) ・ [FASTCRCカーネル照合](fast-kernel-check.csv) ・ [ビルド設定](build.ps1) ・ [候補マニフェスト](../phase40/manifest.json)

本記録は独立ビルドの結果。採用・累積統合後のHW3/HW5ビルド、PC回帰テスト、速度やバス・SD Autoの実機確認は採用版で実施する。Actions起動・本体書き込みはなし。

## 第41段階以降の引き継ぎ

- 第40段階の採否と累積統合には、ここにある16候補の実測値をそのまま使う。第40段階の独立計測はやり直さない。
- 第41段階以降は、実装を担当するチャットが候補作成、GitHub Actionsへの計測投入、結果確認、採否判断、累積統合まで進める。共通基準と16候補の独立ビルド、Flash・静的RAMの増減計測はActionsで行う。途中経過のCodexへの引き継ぎは不要。
- ローカルでのビルドや実機確認が必要になった時点で、採用候補を累積統合した版のコミットと検証項目をCodexに渡す。ローカルではその統合版をビルド・検証する。
