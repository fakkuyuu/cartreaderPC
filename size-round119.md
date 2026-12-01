# 第119回万引き大会

基準は第118回の採用確定ソース `0acb4fde18b9c194dd5cc5cf44e9c87287f09af6`。HW3・Portable V15.5・AVR GCC 15.2.0・FLASH OFFでの実測はFlash 193,752 B、静的RAM 5,108 B。16候補はすべてこの基準の直接の子。各候補の独立計測と累積統合でFlashが減り、静的RAMが増えない場合に採用する。実機確認は未実施。

| # | 内容 | 候補ID | 独立コミット |
|---:|---|---|---|
| 1 | NESのマッパー番号3桁の選択・描画を共通化 | `r119-nes-indexed-digit-editor` | [`96ab261d`](https://github.com/fakkuyuu/cartreaderPC/commit/96ab261dbcccc269b5273c2d999a3dac44ef6947) |
| 2 | MDの容量補正41行のグループ番号を4ビット化 | `r119-md-packed-size-fix-groups` | [`ac6dea32`](https://github.com/fakkuyuu/cartreaderPC/commit/ac6dea325f401a2ae1255af9801ec91a5ce4e41a) |
| 3 | SNES・SFメモリの通常バンク数計算を共通化 | `r119-snes-sfm-bank-count` | [`384083de`](https://github.com/fakkuyuu/cartreaderPC/commit/384083deca954872b3bded733a45aa4964f81f67) |
| 4 | SNES・SFメモリのSRAM容量指数を範囲付きシフトで展開 | `r119-snes-sfm-sram-exponent` | [`564a0596`](https://github.com/fakkuyuu/cartreaderPC/commit/564a05966288bca5cf0786c34a6d40670072dc95) |
| 5 | SNES・SFメモリのヘッダー異常表示を共通化 | `r119-snes-sfm-corrupt-header-display` | [`b8791d18`](https://github.com/fakkuyuu/cartreaderPC/commit/b8791d18b938d66ba5bc1d16c97f4e2bae1e2601) |
| 6 | SNESのチップ表示でRAM・SAVEの文字列末尾を共有 | `r119-snes-chip-label-suffixes` | [`1e9bc450`](https://github.com/fakkuyuu/cartreaderPC/commit/1e9bc4502321d0ecc6dce0ded8831480c004756e) |
| 7 | GBAデータベースのシリアル欄読み出しを共通化 | `r119-gba-db-serial-field` | [`e84449ab`](https://github.com/fakkuyuu/cartreaderPC/commit/e84449ab565d7acabd10d31c79a6b471f7dfc3ee) |
| 8 | GBAデータベース選択確定時のループ終了処理を集約 | `r119-gba-db-selected-exit` | [`a1393d8c`](https://github.com/fakkuyuu/cartreaderPC/commit/a1393d8c27aeebd24f356c0fa2fdfd20f9cbba7c) |
| 9 | SFメモリのゲーム切り替え後の処理を共通化 | `r119-sfm-game-selection-tail` | [`e7d09a0d`](https://github.com/fakkuyuu/cartreaderPC/commit/e7d09a0d7437e778c86e334635482f4b69eb8171) |
| 10 | スーファミターボのスロットA・B選択を共通化 | `r119-st-slot-menu-dispatch` | [`e1d83284`](https://github.com/fakkuyuu/cartreaderPC/commit/e1d83284e9e287dfa4d3175a05b9198e7aeb33a6) |
| 11 | ファイルブラウザのディレクトリを開く処理を共通化 | `r119-browser-directory-open` | [`b8452e21`](https://github.com/fakkuyuu/cartreaderPC/commit/b8452e2162233eff1995e768d97b1d88823c0a0e) |
| 12 | NGPのメーカーID・デバイスIDのレポート出力を共通化 | `r119-ngp-chip-id-line` | [`e658e9c0`](https://github.com/fakkuyuu/cartreaderPC/commit/e658e9c0d2442b681703f25b709af2ddf2dd59d5) |
| 13 | 単体自動吸い出しの初期状態設定を共通化 | `r119-auto-enter-first-stage` | [`73cd60d6`](https://github.com/fakkuyuu/cartreaderPC/commit/73cd60d65a6a6629ebf2b3e2c37f694e197842f1) |
| 14 | MDのEEPROM容量指数と種類を1バイトに格納 | `r119-md-eeprom-size-code` | [`e16cf8d5`](https://github.com/fakkuyuu/cartreaderPC/commit/e16cf8d5b754b769f17da2244db05fe42ebc3602) |
| 15 | SNESデータベースの4文字・8文字の読み出しを共通化 | `r119-snes-db-checksum-fields` | [`dffde666`](https://github.com/fakkuyuu/cartreaderPC/commit/dffde66623d69c559b2aa01027d007ce6517438c) |
| 16 | NGP・WS・VBで既存のボタン待ち表示関数を再利用 | `r119-handheld-wait-prompt` | [`42cf0ed1`](https://github.com/fakkuyuu/cartreaderPC/commit/42cf0ed11532645880c528460f9a915b993ff47a) |

## 差分と過去案の比較

1. Use a three-digit buffer for display and editing. Retain the asymmetric up/down handling when hundreds changes to two, plus PC direct entry. Prior: Earlier digit and underline trials adjusted single branches; this shares the selected digit and rendering loop.
2. Store two of the 14 size group indices per byte, alongside 41 ordered checksum keys. Read the packed group only after the checksum matches. Prior: R105 shared size pairs and R107 unified the scan; the group number still occupied one byte per key.
3. Share the normal header bank count calculation between SNES and SF Memory with the original signed-long arithmetic. Prior: Prior SNES header trials outlined the entire check or changed checksum gates; special chip overrides and read order are separate.
4. Share a bounded SRAM exponent decoder; preserve byte wrap before the shift, and the distinct SF Memory handling of 255. Prior: R118 tested header text parsing. This targets only post-read SRAM geometry.
5. Share the identical three-line corrupt-header display and screen clear; retain caller-specific prompts and error resets. Prior: Earlier header trials focused on checksum or text parsing, not the error display.
6. Share RAM and SAVE with the suffixes of DSP1 RAM and DSP1 SAVE inside the existing relocatable chip-name pool. Prior: Existing chip-name offsets are retained; no added pointer table or run-time string assembly.
7. Share the 9-byte checksum skip and four single-byte serial reads used for both search and browsing. Retain short-read conversion and terminator. Prior: R83 outlined the full lookup. This targets a repeated fixed field inside it.
8. Leave all three entry-selection loops directly on confirmation. Both EOF and selection still use the same file close and logging restoration. Prior: R83 extracted the full lookup; this removes its propagated Boolean and two repeated tests.
9. Select the game-code row once and share the name copy, cartridge-info call and mode assignment after successful switching. Prior: R118 tested code extraction in getGames; this is the menu continuation and preserves timeout, retries and bus calls.
10. Pass the two slot menu indices directly to the shared slot handler. Retain the reset and unknown-choice paths. Prior: R118 changed slot detection and geometry after dispatch; here both menu calls share one dispatch site.
11. Share the two identical directory opens and their clear-screen/fatal error branch during file-count and page rendering. Prior: R112 and R117 changed row labels. Ordinals, names, sorting and file selection are unchanged.
12. Share the diagnostic label, lower-case unpadded base-16 conversion and line ending for both chip IDs. Prior: R115 removed String concatenation from the two lines. This shares their post-R115 implementation.
13. Share the three assignments common to preset boot and manual automatic start; manual-only candidate/error resets stay at the call site. Prior: R118 shared the device name table; this targets entry into the first stage.
14. Store the EEPROM size exponent and type in one byte per group, decoding only for a matched header checksum. Prior: R110 grouped equal EEPROM settings; here each group becomes two bytes including its endpoint.
15. Share the ordered single-byte reads and NUL termination of the four- and eight-character database fields. Prior: Previous DB trials addressed uniqueness or display labels. Offsets and the short-read byte conversion remain identical.
16. Use the linked prompt/update/wait sequence at NGP, WS and Virtual Boy UI sites. The existing operations and order are identical. Prior: Previous menu string and geometry trials did not replace these three cores’ common wait tail.

## 投入前の照合

第118回最終ビルドのシンボル表・逆アセンブルと、結果ブランチの候補台帳を使用。16件を試験的に順に適用して競合なし。MD容量補正の41行とEEPROM設定11組、両機種のSRAM指数全512通り、NES桁編集の1,800通りを照合。
