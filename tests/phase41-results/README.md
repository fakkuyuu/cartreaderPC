# 第41段階：速度保護付きサイズ削減・最終結果

**16 案から 10 案を採用し、通常設定の HW3 は Flash 486 B・静的 RAM 18 B、HW5 は Flash 504 B・静的 RAM 18 B を削減した。** 不採用は 6 案、競合保留は 0 案。controller test 有効設定を含む 4 profile の容量・速度保護・最終再ビルド確認を通過し、[最終 run 47768341431](https://github.com/fakkuyuu/cartreaderPC/actions/runs/47768341431) で公開した。

基準は [edda3dd2f02dbb18540f29c04f4a8d278203f383](https://github.com/fakkuyuu/cartreaderPC/commit/edda3dd2f02dbb18540f29c04f4a8d278203f383)、測定した最終 firmware は [0b38f7f9db0c68570d5a9f91ad02924eba37706c](https://github.com/fakkuyuu/cartreaderPC/commit/0b38f7f9db0c68570d5a9f91ad02924eba37706c)。Actions による公開 commit は [8aab2c19f64056e0fb398d2750fe5b6dfc20bedf](https://github.com/fakkuyuu/cartreaderPC/commit/8aab2c19f64056e0fb398d2750fe5b6dfc20bedf)、実行 workflow は [df60e844ec5d1bc5599093bbe57ab4317c7679dd](https://github.com/fakkuyuu/cartreaderPC/commit/df60e844ec5d1bc5599093bbe57ab4317c7679dd)。公開した firmware tree と測定 commit の一致、基準からの履歴、採用 10 commit、公開 Config と PC companion アプリ側（`pc/`）のソースの同一性を [final-source-verification.json](final-source-verification.json) に記録した。

## 最終容量

| 設定 | 基準 Flash B | 最終 Flash B | 差 B | 基準 RAM B | 最終 RAM B | 差 B |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| HW3（通常設定） | 193,872 | **193,386** | **-486** | 4,934 | **4,916** | **-18** |
| HW5（通常設定） | 184,606 | **184,102** | **-504** | 4,946 | **4,928** | **-18** |
| HW3（controller test 有効） | 203,086 | **202,712** | **-374** | 5,204 | **5,202** | **-2** |
| HW5（controller test 有効） | 193,646 | **193,224** | **-422** | 5,216 | **5,214** | **-2** |

Flash は `.text + .data`、静的 RAM は `.data + .bss + .noinit`。heap と stack 最大使用量は含まない。上表は採用した組合せを再ビルドした実測値であり、独立差分の合計から推定した値ではない。詳細は [integration.json](integration.json)。

## 16 案の測定値と最終採否

独立差分は、各候補だけを共通基準の HW3 `193872 / 4934 B` に適用した値。採用した 10 案は、追加時の全 required profile の容量・速度保護を通過した。累積測定の順序、各 profile の増減、rollback の記録は `integration.json` に残す。

| # | 候補（リンクは独立測定 commit） | 独立 Flash 差 B | 独立 RAM 差 B | 最終判定 | 確認内容／不採用理由 |
| ---: | --- | ---: | ---: | --- | --- |
| 1 | [GB：マッパー名の直接参照](https://github.com/fakkuyuu/cartreaderPC/commit/d2d37901814c9f751d6e349acebb729ea9bf93b8) | +14 | 0 | 不採用（独立容量増） | 独立 Flash が 14 B 増加し、容量条件を満たさない。 |
| 2 | [MD：ROM 容量補正の照合を byte 化](https://github.com/fakkuyuu/cartreaderPC/commit/443687ea26f0dd6e043b392f9b3231750506423a) | +6 | 0 | 不採用（独立容量増） | 独立 Flash が 6 B 増加し、容量条件を満たさない。 |
| 3 | [GBA：セーブ Flash 書込→検証の呼出共有](https://github.com/fakkuyuu/cartreaderPC/commit/e616c96167b17974c49003607d1b8945c9076023) | -24 | 0 | 不採用（累積 HW5） | HW3 は -24 B だが、累積 HW5 が直前採用状態から +204 B。PC 命令の guard 差もあり、候補を戻した。 |
| 4 | [GBA：ヘッダーエラー表示の関数分離](https://github.com/fakkuyuu/cartreaderPC/commit/a75105b20aa409d1b065231dfeb1791f61aa9290) | +30 | 0 | 不採用（独立容量増） | 独立 Flash が 30 B 増加し、容量条件を満たさない。 |
| 5 | [N64：EEPROM ページ数設定を共通化](https://github.com/fakkuyuu/cartreaderPC/commit/e27fe5a77bfcfffb464f16236158f7ad93fd5224) | -22 | 0 | **採用** | 検出・手動選択後の更新を共有。他の save type で既存ページ数を保つ挙動も同値。 |
| 6 | [N64：無効設定時の test 状態生成を抑制](https://github.com/fakkuyuu/cartreaderPC/commit/4011921603a8a5ea38d0ef3ff921ba7d9f4330bb) | -112 | -16 | **採用** | 既存機能フラグに条件を揃える。この候補単独では、有効設定 HW3/HW5 の HEX が元と完全一致。 |
| 7 | [SNES：チップ ID・速度の状態を byte 化](https://github.com/fakkuyuu/cartreaderPC/commit/218391b7a1036d165cfa68cf7ccfac43c4030ebf) | -200 | -2 | **採用** | 全代入の範囲を確認。ヘッダー値・表示・転送選択を保持し、静的 RAM も減少。 |
| 8 | [SNES：バンク数を 16 bit 算術で算出](https://github.com/fakkuyuu/cartreaderPC/commit/f0d3ca0b89b25a31580ec3cfd6b2d3675d22f8e3) | -12 | 0 | **採用** | 基準 AVR 命令の挙動を全 65,536 入力×2 分岐で確認した修正版。 |
| 9 | [SNES：DB の 2 桁・3 桁読取を共通化](https://github.com/fakkuyuu/cartreaderPC/commit/e493953d563e60842f72f5cb1048ac21287722bc) | -80 | 0 | **採用** | 読取順・回数・区切り・EOF/不正 byte を含めて同値を確認。 |
| 10 | [SNES：ヘッダーチェックサムの相補判定](https://github.com/fakkuyuu/cartreaderPC/commit/9f31e768d5e366cecd850bffebf0a58f4ba8e022) | -28 | 0 | **採用** | 最終判定を byte の補数関係で表現。非ゼロ条件とそれ以前の判定を保持。 |
| 11 | [NES：選択済みヘッダーを再利用](https://github.com/fakkuyuu/cartreaderPC/commit/c1bb634fc82f4b96e1008f6cdf328567a9117911) | -10 | 0 | **採用** | 必ず先行する読取処理の復号結果を利用し、二重復号と一時領域を除去。 |
| 12 | [共通：自己診断ピンの範囲判定を整理](https://github.com/fakkuyuu/cartreaderPC/commit/f18d67c6c977c51bdf47f87bfa52c8a2801f11b5) | -10 | 0 | **採用** | 全 256 入力で同じピン集合。ピン操作の順序・遅延を保持。 |
| 13 | [共通：ログ接頭辞を Flash 上で照合](https://github.com/fakkuyuu/cartreaderPC/commit/d8d9f960bdeb8b0fd8f93cd87f175ba1560a096a) | +4 | 0 | 不採用（独立容量増） | 独立 Flash が 4 B 増加し、容量条件を満たさない。 |
| 14 | [PC：メタデータの容量 4 byte コピー](https://github.com/fakkuyuu/cartreaderPC/commit/676bb0b3351bac73fec4d2b811d07db16618b683) | -8 | 0 | **採用** | 幅・little endian を確認して固定長 memcpy を使用。通信・CRC 内部処理は保持。 |
| 15 | [SD：ルートディレクトリ操作を共通化](https://github.com/fakkuyuu/cartreaderPC/commit/42068e523cfe0ba2959a60c72b92689a77bb55f0) | -150 | 0 | 不採用（速度保護） | 独立では -150 B だが、RCALL→CALL 等の実命令差が 17 PC 比較項目に残り、採用条件を満たさない。 |
| 16 | [共通：保存名のコピー位置を byte 化](https://github.com/fakkuyuu/cartreaderPC/commit/c645100f17b8fc1a838d3a80b4c390861ad5197d) | -4 | 0 | **採用** | 96 byte バッファへの範囲確定後だけ型を縮小。拡張子・UTF-8 境界・終端処理を保持。 |

独立測定は [run 47764075258](https://github.com/fakkuyuu/cartreaderPC/actions/runs/47764075258)。元 JSON の全 16 案は測定 `status=ok`、元の速度判定は `review_required` として履歴を維持している。保存 ELF をレビュー済み guard で再解析した結果、15 案が一致し、directory 案に実命令差が残った。独立ビルドや台帳登録を重複させず、その結果から累積選定した。[independent-results.json](independent-results.json)・[independent-request.json](independent-request.json)・[guard-review.json](guard-review.json)

SNES バンク算術は、元 C++ 式の定義済み範囲 `0..2047` で数学的に同値。それ以外も含む全 65,536 word 値×2 分岐では、基準 GCC 15.2 の実 AVR 命令に一致する修正版を採用した。SNES DB 読取は EOF を含む 17,040,642 ケースで確認している。これらの検証条件も候補 metadata に記録した。

## 速度保護と全設定での採用判定

- **HW3 の通常／controller 有効設定:** FAST kernel 10 関数＋共通 return 2 関数、PC 送信・再送・prefetch 等 26 関数、GBA ROM callback 1 関数の全命令列を比較し、変更 0。
- **HW5 の通常／controller 有効設定:** 対象 profile の PC 26 関数＋ROM callback 1 関数を比較し、変更 0。HW3 の FAST kernel 12 関数は HW5 の比較対象には含めない。
- **CRC と source:** CRC32 表の 1 個・1,024 B・near 範囲内を確認し、HW3 は 256 B alignment も必須。FAST assembly、SD pipeline、PC 転送・CRC・payload、GBA inline helper／callback の source を固定した。
- **命令取得:** ELF symbol の明示サイズから全範囲を取得し、GCC 15 の内部 label による途中切れを防ぐ。objdump は `-d -z`。旧 artifact の省略 NOP は ELF の実バイトで証明できる場合だけ復元する。
- **アドレス差:** 実 ELF で確認した prologue 戻り先、既知 6 target の code pointer、指定 SRAM object 参照のみを照合用に正規化する。直接戻り／単一 JMP trampoline、opcode、命令幅、register、frame、callee offset、未証明の即値の差は維持する。

各 trial で HW3・HW5 を確認し、controller 候補の追加時および採用後は有効設定の HW3・HW5 も確認した。通常 HW3 は直前採用状態から少なくとも一方の容量が減少、通常 HW5 は非増加、有効設定 2 profile は元の有効設定 baseline から非増加を要求する。全 profile が通過してから状態を進め、不合格は直前の採用状態へ戻す。[profile policy](https://github.com/fakkuyuu/cartreaderPC/blob/df60e844ec5d1bc5599093bbe57ab4317c7679dd/.github/scripts/phase41-profile-policy.ps1)

最終 4 profile を再ビルドし、全 guard が `ok`、採用時の Flash／RAM・HEX・Config・board／controller 設定と一致した。元の run／attempt／workflow／request／候補 head／台帳 entry の照合も維持している。現用 guard は [df60e844 の phase41-check.py](https://github.com/fakkuyuu/cartreaderPC/blob/df60e844ec5d1bc5599093bbe57ab4317c7679dd/.github/scripts/phase41-check.py)、累積処理は [phase41-integrate.ps1](https://github.com/fakkuyuu/cartreaderPC/blob/df60e844ec5d1bc5599093bbe57ab4317c7679dd/.github/scripts/phase41-integrate.ps1)。guard fixture 25 件と resume fixture 9 件は独立 review でも通過した。 profile policy／rollback の 16 assertions も最終 Windows run で成功した。

**実機の秒数・MB/s は未測定。** 今回確認したのは、保護対象の命令列・source・ビルド条件の維持と回帰比較である。

## N64 controller test の機能確認

採用した N64 候補は、既存 `ENABLE_CONTROLLERTEST` が無効のときだけ、使われない test 用 global `String` などの生成を抑える。独立測定で Flash -112 B、静的 RAM -16 B。既定設定や Controller Pak／JoyBus の機能を維持する。候補単独で controller test を有効にすると、HW3／HW5 とも基準と **HEX 全体・ELF .text が byte 単位で完全一致**した。[n64-feature-equivalence.json](n64-feature-equivalence.json)

最終構成では他の採用案も組み合わさるため、有効設定の HEX 全体が基準と同一という意味ではない。最終の有効設定は上表の容量となり、両 board で速度保護と採用時 HEX の再現を通過した。

## 再現条件とバイナリ識別

| 項目 | 固定条件 |
| --- | --- |
| 独立測定 | run `47764075258`、attempt `1`、workflow `373e7623587351144e019e8fe944f26302922c9f` |
| 最終累積 | run `47768341431`、attempt `1`、workflow `df60e844ec5d1bc5599093bbe57ab4317c7679dd` |
| 環境 | Windows Actions、Portable V15.5、AVR GCC 15.2.0、SdFat 2.3.0 |
| Target | Arduino Mega 2560、HW3／HW5、controller test 無効／有効 |
| 有効 core | GBX、MD、N64、NES、SMS、SNES |
| 最適化・link | `-Os`、`-mcall-prologues`、`-Wl,--relax` |
| Config | 公開 `Config.h` は基準と同一。board／controller test 切替はビルド用コピーのみ |
| Portable archive SHA-256 | `e39b323226cb4dc668e69a3e678926f3a9ad4ec7d2c5e48301bc55b5b293eab4` |

FAST profile は次の定義を固定し、`SPI_DRIVER_SELECT=3` は sketch と SdFat の compile command の両方で確認した。[build 手順](https://github.com/fakkuyuu/cartreaderPC/blob/df60e844ec5d1bc5599093bbe57ab4317c7679dd/.github/scripts/phase41-build.ps1)

```text
-DSPI_DRIVER_SELECT=3
-DOPTION_GBA_SD_CRC_MODE=1
-DOPTION_SNES_SD_FASTCRC=1
-DOPTION_SD_ROM_COMMON_SETUP=1
-DOPTION_SD_ROM_WRITE_FAST=1
-DOPTION_SNES_SD_PREFETCH=1
-DOPTION_SD_OTHER_FASTCRC=1
-DOPTION_SD_OTHER_PREFETCH=1
-DOPTION_GB_SD_AVR=1
-DOPTION_MD_SD_AVR=1
-DOPTION_N64_SD_PREFETCH=1
-DOPTION_SD_ROM_SPARSE_PROGRESS=1
-DOPTION_VERBOSE_PROFILE=0
```

| 最終 HEX | SHA-256 |
| --- | --- |
| `final-hw3/firmware.hex` | `C0C2810B9733E8339BD19A0111E0AFB4F56523B4FAF04EFBA20DBA0986FD7204` |
| `final-hw5/firmware.hex` | `CC0CC9F651F4EFF7545FF65D17CD7C4E1C8337BA358AD0F8AB7D8861A03DCE85` |
| `final-controller-hw3/firmware.hex` | `BD23BF5788CA8E492C76B0820DF755F54F537698A907572DB4E40DFA401E09E5` |
| `final-controller-hw5/firmware.hex` | `5AF7BD7F8C7231000748D6F65337DF51A663D4BD89938501350F759EAB05EE73` |

| ビルド用 Config | SHA-256（基準・最終で同一） |
| --- | --- |
| HW3（通常設定） | `77051667566415A57DE496238D9B42A4E9DC62229A73E526993F8D6462EB80EA` |
| HW5（通常設定） | `5029F46E1E68FCB2A66B6EF40D377E0893BFA93200D1CB13F5C3B2ECF4A72D3E` |
| HW3（controller test 有効） | `FC3999960FB4B10FAFF91B57050CA0F15A71419402BBF44A1EA9B442E82801D7` |
| HW5（controller test 有効） | `35BB1DB0D1E2E3E3F6CE10AFEDC46468C5ECC8787930D3F8B8C6CFF3AFBF108E` |

基準・採用時・最終の hash と容量は [integration.json](integration.json) に記録。 ダウンロードした integration JSON と公開済み JSON、manifest の run／firmware／公開 commit、実 HEX 4 本の SHA-256 の一致も [final-artifact-verification.json](final-artifact-verification.json) で確認した。最終 4 設定の HEX／ELF、map、size、disassembly は [phase41-integration artifact](https://github.com/fakkuyuu/cartreaderPC/actions/runs/47768341431/artifacts/16038885990) に含まれる。

## 校正と、停止した初回累積の扱い

校正対象 `8e2d3dbe5bd9956bad2edede8d400a0b6de7ea8f` は、過去の local 記録が `193984 / 4934 B`、今回の固定 Actions 環境が `194022 / 4934 B`。**Flash +38 B の原因は未解明として残す。** 別 tag と固定 path を含む計 3 回は容量・HEX・保護命令列が同一だった。診断用 `-flto-partition=none` は別 profile のため採用していない。差分は全て同じ Actions 環境の現基準 edda3dd2 から算出し、過去値を上書きしていない。[校正 run 47762941227](https://github.com/fakkuyuu/cartreaderPC/actions/runs/47762941227)・[calibration-diagnostics.json](calibration-diagnostics.json)・[calibration-evidence.json](calibration-evidence.json)

[初回累積 run 47765983209](https://github.com/fakkuyuu/cartreaderPC/actions/runs/47765983209) は、HW3 で 11 案を通過した後、最終 HW5 の `gbaRetryTransfer` などに実際の RCALL／CALL 幅の変更が見つかり停止した。停止時の HW3 `193362 / 4916 B`、HW5 `184290 / 4928 B` は **不合格構成の診断値であり、最終値・最終削減量には使っていない**。各 trial で全対象 profile を確認する処理へ改め、最終 run で 10 案を採用した。

同じ旧 HW5 で CRC16 表の内容は一致していたが、`0x3554 → 0x2e7e` の移動に伴う計算では **256 入力中 63 入力で SREG の H が変化**する。表の内容一致だけで状態同値とは扱わない。調査した狭い CRC16 正規化案は未採用・未公開であり、現用 guard を変更する追加 run は行っていない。[hw5-rejection-proof.json](hw5-rejection-proof.json)

## PC 回帰と SD host tests

最終 run では `pc/requirements.txt` の `pyserial==3.5` を導入し、基準と最終を別 process で実行した。結果は **新規 failure／error／unexpected success／skip が全て 0、既存の各 ID まで一致**。既存失敗を含む比較であり、PC の全テスト成功を意味しない。[regression.json](regression.json)

| PC テスト結果 | 基準 | 最終 |
| --- | ---: | ---: |
| 実行数 | 328 | 328 |
| failures | 7 | 7 |
| errors | 8 | 8 |
| skipped | 2 | 2 |
| unexpected successes | 0 | 0 |

既存 failures は N64 retry と CRC DB hook の旧ソース文字列 assertion 各 1 件、および host DB record search の 5 subTests。errors 8 件は `test_storage_restore.RestoreTests` の抽出 fixture における `NameError: name 'batch' is not defined`。skips 2 件は native binary 未供給による。候補適用前の [通常 CI 47764075411](https://github.com/fakkuyuu/cartreaderPC/actions/runs/47764075411/job/146445091157) でも同じ件数で、ImportError／ModuleNotFoundError は 0 件だった。既存の原因・ID は [baseline-pc-tests.json](baseline-pc-tests.json)、最終の比較結果は `regression.json` に残す。

failure と error は別区分で比較し、同じ ID の failure→error も不一致とする。今回の base/final は全記録が一致した。SD host C++ tests は次の **8 件すべて成功**。[host-cpp.json](host-cpp.json)

| SD host C++ test | 結果 |
| --- | --- |
| `test_sd_log_bulk` | 成功 |
| `test_sd_progress_panel` | 成功 |
| `test_sd_dump_directory` | 成功 |
| `test_sd_rom_write_scope` | 成功 |
| `test_sd_fastcrc_shared` | 成功 |
| `test_sd_fastcrc_tight_guard` | 成功 |
| `test_sd_rom_pair_pipeline` | 成功 |
| `test_phase35_sd_buffer_and_retry` | 成功 |

## 使用する成果物と PC companion

firmware は上記の最終 commit `0b38f7f9db0c68570d5a9f91ad02924eba37706c` を使用する。配布用 HEX／ELF は [integration artifact 16038885990](https://github.com/fakkuyuu/cartreaderPC/actions/runs/47768341431/artifacts/16038885990)、PC／host 回帰の JSON とログは [regression artifact 16037939575](https://github.com/fakkuyuu/cartreaderPC/actions/runs/47768341431/artifacts/16037939575)、元結果の照合記録は [precheck artifact 16036697730](https://github.com/fakkuyuu/cartreaderPC/actions/runs/47768341431/artifacts/16036697730) を参照。いずれも [成功した最終 run](https://github.com/fakkuyuu/cartreaderPC/actions/runs/47768341431) の artifact である。

PC companion は既存の [7e24922cfdf93163fbc406984f0c0e18c7cfafa7](https://github.com/fakkuyuu/cartreaderPC/commit/7e24922cfdf93163fbc406984f0c0e18c7cfafa7) を継続する。物理 SD の PC Auto／BootDump を既存 target へ拡張した版。今回、PC companion アプリ側（`pc/`）のソースと公開 Config は変更していない。機能を削除せず、保護対象の転送処理を維持した削減として記録する。

根拠一覧: [integration.json](integration.json)・[independent-results.json](independent-results.json)・[independent-request.json](independent-request.json)・[guard-review.json](guard-review.json)・[n64-feature-equivalence.json](n64-feature-equivalence.json)・[hw5-rejection-proof.json](hw5-rejection-proof.json)・[calibration-diagnostics.json](calibration-diagnostics.json)・[calibration-evidence.json](calibration-evidence.json)・[baseline-pc-tests.json](baseline-pc-tests.json)・[regression.json](regression.json)・[host-cpp.json](host-cpp.json)・[final-source-verification.json](final-source-verification.json)・[final-artifact-verification.json](final-artifact-verification.json)
