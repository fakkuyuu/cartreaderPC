# 第120回万引き大会

基準は第119回の自動統合確定コミット [`f872bb71013b32b7dd4ad6cb91717a32fbcddea4`](https://github.com/fakkuyuu/cartreaderPC/commit/f872bb71013b32b7dd4ad6cb91717a32fbcddea4)。Arduino Mega 2560 の `hw3-flash-off` 実測は Flash 193,444 B、静的RAM 5,108 B。第120回の目標は合計100 B以上のFlash削減。候補の単独差分と累積値はActionsで計測する。

Flash・静的RAMの両方が増えず、少なくとも一方が減れば採用する。例外として、Flashの増加が1〜32 Bで静的RAMの削減がその増加量の2倍以上の場合も採用する。依頼は `bounded_flash_for_double_ram`、`auto_integrate: true`、`dry_run: false`。

| # | 変更内容 | 独立ブランチ | コミット |
|---:|---|---|---|
| 1 | WonderSwanのチェックサム対象を512 Bブロックごとに決め、最終2 Bの除外を維持する。 | `experiment/size-r120-ws-block-checksum` | [`3d033cb37c47847bbd2c34b654f411a5cd82fcbb`](https://github.com/fakkuyuu/cartreaderPC/commit/3d033cb37c47847bbd2c34b654f411a5cd82fcbb) |
| 2 | NESの対応マッパー196件を二分探索し、番号の検証と容量取得で同じ検索を使う。 | `experiment/size-r120-nes-binary-mapper-index` | [`73ec2f82aedd47fbb70d2a18e74160551ee34126`](https://github.com/fakkuyuu/cartreaderPC/commit/73ec2f82aedd47fbb70d2a18e74160551ee34126) |
| 3 | MDのロックオン本体とSonic 2の識別を既存のFlash文字列照合にそろえる。 | `experiment/size-r120-md-lockon-entry-and-sonic2` | [`b0087fc6b0471aff39b64a8450622395d941a4fb`](https://github.com/fakkuyuu/cartreaderPC/commit/b0087fc6b0471aff39b64a8450622395d941a4fb) |
| 4 | SMSとSNESの既定名UNKNOWNを既存のFlash文字列からコピーし、8バイト目で終端する。 | `experiment/size-r120-sms-snes-unknown-name` | [`cdc0d5ef75e34018745aea8dcfce6e9347c56908`](https://github.com/fakkuyuu/cartreaderPC/commit/cdc0d5ef75e34018745aea8dcfce6e9347c56908) |
| 5 | GBとGBAのヘッダー異常時に、3行の空行とボタン案内の先頭行を共通化する。 | `experiment/size-r120-gb-gba-header-retry-prompt` | [`a1bf72736d43502af7c4c98f4562c6a708445e68`](https://github.com/fakkuyuu/cartreaderPC/commit/a1bf72736d43502af7c4c98f4562c6a708445e68) |
| 6 | GBAとN64でカート名・シリアル・版・ROM容量見出しの表示を共通化する。 | `experiment/size-r120-gba-n64-cart-info-heading` | [`a496b0e4cb82fffe3bb34dd12e7230578a8034b3`](https://github.com/fakkuyuu/cartreaderPC/commit/a496b0e4cb82fffe3bb34dd12e7230578a8034b3) |
| 7 | 4機種のセーブ検証失敗5か所で、既存のエラー件数表示を再利用する。 | `experiment/size-r120-save-verify-error-count` | [`380a46b3fe5bebdf76710a97b1d6885b4843f063`](https://github.com/fakkuyuu/cartreaderPC/commit/380a46b3fe5bebdf76710a97b1d6885b4843f063) |
| 8 | NESとMSXの書込画面で、選択したパスとファイル名を表示する処理を共通化する。 | `experiment/size-r120-nes-msx-selected-write-file` | [`b96e885105157c2658fc0b776f6e75368abbef7f`](https://github.com/fakkuyuu/cartreaderPC/commit/b96e885105157c2658fc0b776f6e75368abbef7f) |
| 9 | SD→PCコピーの固定パス23 BをFlashに置き、ファイル操作中だけRAMへコピーする。 | `experiment/size-r120-pc-browser-token-flash` | [`8e0c30fd00d47a00fb41dae91440377b445be1b6`](https://github.com/fakkuyuu/cartreaderPC/commit/8e0c30fd00d47a00fb41dae91440377b445be1b6) |
| 10 | SD→PCコピーの進捗表示間隔を既存値の1,000 msに固定し、静的変数1個を除く。 | `experiment/size-r120-pc-copy-fixed-cadence` | [`fdec6ddb2785561c47e87c573c7c495201249865`](https://github.com/fakkuyuu/cartreaderPC/commit/fdec6ddb2785561c47e87c573c7c495201249865) |
| 11 | NGPのアプリIDを16ビット値で判定し、表示用には従来どおり4桁の大文字16進数を作る。 | `experiment/size-r120-ngp-numeric-app-id` | [`3ff8ce33be9a5c159637fb23cb2c984d87951a98`](https://github.com/fakkuyuu/cartreaderPC/commit/3ff8ce33be9a5c159637fb23cb2c984d87951a98) |
| 12 | NESの2本のCRC32をローカル変数で更新し、8 KiB読了後に確定値を格納する。 | `experiment/size-r120-nes-local-header-crcs` | [`17b64e288a69d2c9f41ed626f70d84cbed95a6d9`](https://github.com/fakkuyuu/cartreaderPC/commit/17b64e288a69d2c9f41ed626f70d84cbed95a6d9) |
| 13 | GBとMDのSRAM保存後のファイルクローズ・保存先表示・画面更新を共通化する。 | `experiment/size-r120-gb-md-save-completion` | [`eb38b38a7bedba02dab3709368255ed937967aeb`](https://github.com/fakkuyuu/cartreaderPC/commit/eb38b38a7bedba02dab3709368255ed937967aeb) |
| 14 | Virtual Boyの手動容量5種を64 KiB単位の5バイト表にする。 | `experiment/size-r120-vb-manual-capacity-bytes` | [`6be55040cd7ba9fd26cdecd13265ca69a138d244`](https://github.com/fakkuyuu/cartreaderPC/commit/6be55040cd7ba9fd26cdecd13265ca69a138d244) |
| 15 | MDのチェックサム3種を既存の16ビット表示関数にそろえ、容量・チェックサム欄の「+」を共有する。 | `experiment/size-r120-md-shared-checksum-and-plus` | [`db916a3c3379d146b0545e9e03e0898fef9a1e19`](https://github.com/fakkuyuu/cartreaderPC/commit/db916a3c3379d146b0545e9e03e0898fef9a1e19) |
| 16 | PC Engineの判定中は容量を16 KiB単位の1バイトで持ち、返却時にKiBへ戻す。 | `experiment/size-r120-pce-capacity-in-sixteens` | [`8da76f604b8c475bde1284d5776074d1e09c7a3c`](https://github.com/fakkuyuu/cartreaderPC/commit/8da76f604b8c475bde1284d5776074d1e09c7a3c) |

## 旧案との差・削減を見込む理由

1. `readROM_WS` — Move the Witch-bank and final-word conditions out of 256 word iterations. Preserve every read, the single block write, 16-bit wrap, progress and the BANC33 LED order. Earlier WS checksum candidates changed header exceptions or text, not the ROM data loop.
2. `lookupMapper_NES`、`setMapper`、`checkMapperSize` — Exploit the strict ascending order of all 196 unique IDs. Share the binary lookup while keeping serial enumeration, missing-ID behavior and bounds decoding intact. r109-nes-mapper-search (+6/0) outlined a linear scan.
3. `getCartInfo_MD`、`mdIdHasPrefix` — The base ID is exactly 14 bytes with a guaranteed NUL at 14. Test its checksum first and preserve the 13-byte Sonic 2 prefix, revision bounds and bank command. r117 moved Sonic 1/3 keys, r118 moved SVP and exception keys. The base cartridge and Sonic 2 comparisons still use separate libc paths.
4. `manual_selectRomSize`、`checkcart_SNES`、`setUnknownPrefixR49` — The two remaining RAM strcpy sites require the terminator as well. Reuse the linked prefix writer and explicitly set byte 7. Other fallbacks retain their existing suffixes. Round 49 shared a seven-byte prefix in GB/GBA/SFM where the following byte had to survive.
5. `getCartInfo_GB`、`getCartInfo_GBA`、`showHeaderRetryPrompt` — Replace four calls at each site with one shared block. Retain distinct errors, recovery text, wait and GB retry behavior. GBA and GB header candidates optimized validation and names. This is the shared display sequence following their different errors.
6. `setup_GBA`、`printCartInfo_N64`、`showCartIdentityAndSizeLabel` — Use existing UI operations in the same order. Keep the N64 nonzero-size guard and platform-specific size formatting and labels. n64-cart-info-tail was a single-system tail trial. This outlines the four identical leading display calls across two cores.
7. `sfmGameOptions`、`svMenu`、`verifySRAM_WS`、`verifyEEPROM_WS`、`vboyMenu`、`showVerificationErrorCount` — The r119 ELF already links the 52-byte showVerificationErrorCount routine. Share only its exact four operations. Preserve pass/fail captions, 32-bit counts and verification state. r50 (+152/0) added a combined success/failure routine. r102 WS (+10/0) combined both outcomes.
8. `writeRAM`、`writeFLASH`、`writeRAM_MSX`、`showSelectedWriteFile` — The active NES RAM and MSX paths print an identical sequence. Keep file browser state and open/errors outside the helper; also reuse it in the matching NES flash path. Earlier path and name trials changed formatting or storage. This shares the existing clear, caption and two output lines at their caller.
9. `copyOnePhysicalFile`、`printBrowserCopyStatus` — The RAM pathname includes its NUL and spans every exists/open/remove call and error exit. Status rendering outside the copy uses the flash overload. Same path bytes and transfer framing. r112-browser-copy-status changed prefixes; r118-copy-request-state moved timer/size state. The ELF still has a separate 23-byte initialized token.
10. `sdCopyProgressDue`、`HybridSdFs::browserRequest` — Only the period becomes constant. Every reachable progress call is inside the copy with the period set to 1000. Timestamp, chunk size, final progress, cancel and SPI/2M paths stay intact. r118-pc-copy-request-state (+76/-8) passed multiple live fields through the copy call.
11. `getCartInfo_NGP` — Round119 disassembly at 0x1cce6 and 0x1ccf4 reads 0x20 then 0x21. Keep those reads explicit, preserve the three exceptions and NUL at cartID[4]. r112 matched four text digits after snprintf. This feeds a single binary ID to the size override and the linked fixed-width formatter.
12. `getMapping` — Allow the two running values to stay in registers. Keep alternating 0x8000/0xE000 reads, CRC table/polynomial, initial and final XORs and both global results; no intermediate reader exists. Prior NES CRC candidates changed string renderers or database matching. This leaves the global initial defaults and subsequent consumers alone.
13. `readSRAM_GB`、`readSram_MD`、`closeAndShowSaveFolder` — Outline the exact four calls at two active save paths, after all data, padding and CRC work. Preserve close notifications and the trailing slash/newline. Existing close helpers display Done or SRAM-written; these two sites display Saved to, folder and a slash.
14. `setRomSize` — One flash byte and a fixed 16-bit shift materialize each size; choice 0 remains 64 KiB, invalid choices preserve cartSize, and cartridge identification runs in every case. r108-vb-manual-capacity (+16/0) used a variable 32-bit shift.
15. `getCartInfo_MD`、`print_Msg_PaddedHex16` — Use the existing padded 16-bit renderer and one flash separator for four sites. Preserve all mode guards, capitalized hex digits, three independent totals and output order. md-checksum-display (+18/0) added a separate MD-only byte-pair helper.
16. `detect_rom_size_PCE` — The nine possible capacities fit 1..160 in these units. Narrow the assignments and special-signature gates. The mirror logic, 384 KiB priority and signature read order are unchanged. r118-pce-mirror-mask (-32/0) changed probe counters and read sharing.

## 投入前の確認

- 結果ブランチの候補台帳1,047件に対し、最終SHAで事前照合。16件すべて計測対象、同一差分の検出0件。全候補が基準の直接の子で、各1コミット、変更はファームのソースのみ。
- 第119回の最終ELFのシンボル表・逆アセンブルとソースを参照。全16案を順に適用でき、組み合わせたソースでPC回帰152件が成功。
- ホスト比較で、WSのチェックサム・出力ブロック・読出し順、NESマッパー全65,536値と交互読出しCRC、NGP全65,536 ID、MDロックオン判定、VBの容量選択、PCEのミラー条件、PCコピーの時刻周回を検証。
- エラー表示、ファイル名、SD・PC保存、単体操作・2M転送の分岐、GPIO操作・NOPを元ソースと照合。機種設定・コンパイラ設定の変更はない。実機は未試験。
