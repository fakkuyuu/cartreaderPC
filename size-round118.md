# 第118回 ファームウェア容量計測

対象は Arduino Mega 2560 の `hw3-flash-off`。作業ブランチは `experiment/size-reduction-phase2`。第117回のRAM再計測と2件の採用後に確定した `aede9bdd239fb35ffe40b17029f92259eb7270af` を全候補の親とする。Flash 194,002 B・静的RAM 5,271 B。実機は未試験。

Flash削減の合計目標は100 B以上。候補の狙いは予測であり、削減量・採用数は今回のActionsで確定する。

単独計測では基準版、累積計測では直前の採用版と比較する。Flashと静的RAMがともに非増加で一方が減る場合、またはFlashが1〜32 B増えて静的RAMがその増加量の2倍以上減る場合に採用する。上限は各案の増分に適用する。

| # | 候補と変更 | 対象関数 | コミット |
|---:|---|---|---|
| 1 | `r118-pce-mirror-mask` HuCardの6種類のミラー候補をビットで管理し、5つの比較を共通ループにする。 | `detect_rom_size_PCE` | [`cd32ab175586af1e5cab18ce6e14a6f3c33353ea`](https://github.com/fakkuyuu/cartreaderPC/commit/cd32ab175586af1e5cab18ce6e14a6f3c33353ea) |
| 2 | `r118-st-slot-geometry` スーファミターボのA・B両スロットで検出とダンプ範囲の計算を共通にする。 | `readSlot` | [`1f6fec55c735313ecb58070c3f97f05d6433543c`](https://github.com/fakkuyuu/cartreaderPC/commit/1f6fec55c735313ecb58070c3f97f05d6433543c) |
| 3 | `r118-st-header-flash-key` スーファミターボの14文字の識別キーをFlashから照合する。 | `getHeader` | [`6be86ab66a54a9d6b15bcb2fb70b682d54d8d7f0`](https://github.com/fakkuyuu/cartreaderPC/commit/6be86ab66a54a9d6b15bcb2fb70b682d54d8d7f0) |
| 4 | `r118-sfm-game-code-cursors` SFメモリのゲームコードを順番に読み、単体ゲームの4文字もループで取得する。 | `getGames` | [`6450c67ef360f4b7c4c2e401a6f7d548d4f8f892`](https://github.com/fakkuyuu/cartreaderPC/commit/6450c67ef360f4b7c4c2e401a6f7d548d4f8f892) |
| 5 | `r118-sfm-command-local-status` SFメモリのコマンド応答をローカル変数で判定し、最後の応答を直接返す。 | `send_SFM` | [`a831771c44c7dd78e8d489eb97cc01d50f36bdb6`](https://github.com/fakkuyuu/cartreaderPC/commit/a831771c44c7dd78e8d489eb97cc01d50f36bdb6) |
| 6 | `r118-sfm-header-text-reader` SFメモリのタイトルと代替コードで、文字を選別しながら読む処理を共通にする。 | `checkcart_SFM`, `copyHeaderText_SFM` | [`5563e8ff8348ac9acec6f3405157a7cdff8e28cb`](https://github.com/fakkuyuu/cartreaderPC/commit/5563e8ff8348ac9acec6f3405157a7cdff8e28cb) |
| 7 | `r118-md-svp-existing-matcher` Virtua RacingのSVP判定2件を、既存のFlash前方一致関数にまとめる。 | `getCartInfo_MD`, `mdIdHasPrefix` | [`69c03f67c777e7cd8f46ac1d5016676fc68d6b8f`](https://github.com/fakkuyuu/cartreaderPC/commit/69c03f67c777e7cd8f46ac1d5016676fc68d6b8f) |
| 8 | `r118-md-exception-title-matcher` MDの個別補正3件の識別キーと、補正後のタイトルをFlashへ移す。 | `getCartInfo_MD`, `mdIdHasPrefix` | [`fe4ef564bba7b4fca77b595b0c74293ee88c4837`](https://github.com/fakkuyuu/cartreaderPC/commit/fe4ef564bba7b4fca77b595b0c74293ee88c4837) |
| 9 | `r118-ngp-report-remaining-lines` NGPのレポートに残る「容量不明」とセクター表見出しの2行をFlashから出力する。 | `scanChip_NGP` | [`0a5a721c038bd06494f24c0832209588889605c1`](https://github.com/fakkuyuu/cartreaderPC/commit/0a5a721c038bd06494f24c0832209588889605c1) |
| 10 | `r118-poke-rom-address-progress` ポケモンミニのROM読取位置を、そのまま512 Bごとの進捗表示にも使う。 | `readROM_POKE` | [`b1290648e0a99b36b1828e9e9aaab44f645662e2`](https://github.com/fakkuyuu/cartreaderPC/commit/b1290648e0a99b36b1828e9e9aaab44f645662e2) |
| 11 | `r118-sms-single-capacity-picker` SG-1000とSMS/GGでROM容量の選択画面を1回の呼び出しにまとめる。 | `manual_selectRomSize` | [`3399ac4b6b7993418a9db84704b13d1a6d162442`](https://github.com/fakkuyuu/cartreaderPC/commit/3399ac4b6b7993418a9db84704b13d1a6d162442) |
| 12 | `r118-gba-four-byte-cart-id` GBAのカートIDを4 B固定長でコピーし、先頭がNULなら4文字の0で埋める。 | `getCartInfo_GBA` | [`839d7c6b80877e287b803f20abf09caf1ca90524`](https://github.com/fakkuyuu/cartreaderPC/commit/839d7c6b80877e287b803f20abf09caf1ca90524) |
| 13 | `r118-vb-direct-serial-capacity` Virtual Boyの25個のシリアルごとに容量フラグを直接引き、2段目の検索を省く。 | `getCartInfo_VB` | [`0a974b5b0608ff5ac9d436453f6c98fe75cea398`](https://github.com/fakkuyuu/cartreaderPC/commit/0a974b5b0608ff5ac9d436453f6c98fe75cea398) |
| 14 | `r118-pc-copy-request-state` SD→PCコピーの読取長と進捗時刻を呼び出し内に持たせ、専用の静的変数3個を除く。 | `HybridSdFs::browserRequest`, `copyOnePhysicalFile`, `sdCopyProgressDue` | [`42cd71873ac94fe687c0ae79b4598773025831a2`](https://github.com/fakkuyuu/cartreaderPC/commit/42cd71873ac94fe687c0ae79b4598773025831a2) |
| 15 | `r118-auto-full-short-labels` 単体操作の正式名と短縮名を、OFFを含む1枚のFlash表から選ぶ。 | `standaloneName`, `standaloneDisplayName`, `standaloneLabel`, `standaloneTarget`, `standaloneHold`, `standaloneTitle` | [`14acbaf06c39fe0bc85b11b9485be8d687be09e9`](https://github.com/fakkuyuu/cartreaderPC/commit/14acbaf06c39fe0bc85b11b9485be8d687be09e9) |
| 16 | `r118-pc-frame-payload-crc` PCの要求・通知フレームで、ペイロード送信とCRC16末尾の出力を共通にする。 | `PcLink::call`, `PcLink::notifyPayload`, `PcLink::writeFramePayload` | [`639ad9ea5a51690a905f989a4882a5257e0b8874`](https://github.com/fakkuyuu/cartreaderPC/commit/639ad9ea5a51690a905f989a4882a5257e0b8874) |

## 過去案との差分と削減の見込み

1. **r118-pce-mirror-mask** — r85-pce-size-detect-noinline (+120/0) only changed inlining. A failed length can never recover. Replace six counters and five copies of the probe body; preserve ascending calls, the unconditional second 512 KiB read, early stop, priorities and special signatures.
2. **r118-st-slot-geometry** — st-header-index (0/0) changed the header loop, not slot selection. Select the first bank once; both slots probe start and start+16 and dump either 16 or 32 banks. Preserve slot-specific error lines and wait.
3. **r118-st-header-flash-key** — st-header-index (0/0) changed address arithmetic. Moves the BANDAI signature out of initialized SRAM while keeping the same 14-character comparison on the sanitized name. The 16 GPIO reads and NOPs stay in the original loop.
4. **r118-sfm-game-code-cursors** — r117-sfm-menu-signature-flash changed the menu signature, leaving both game code paths intact. A nine-read loop can accept at most nine bytes. Use a live 16-bit address and a four-byte fallback loop. Keep the punctuation filter, indexes, terminators and every original bank read.
5. **r118-sfm-command-local-status** — Earlier SFM command candidates target flash programming. This is the MX15001 game-menu handshake. The ELF contains one byte of bss for sfmReady. Its only consumer is this function. Preserve both reads, every command byte and all changes of bus direction.
6. **r118-sfm-header-text-reader** — r112-sfm-header-crc-text (-16/0) changed CRC rendering. Two loops use exactly the same digit and A-through-z ranges. Keep reading after the output cap, use the original fallback offsets, write no extra terminator, and retain checksum, CRC and save-size logic.
7. **r118-md-svp-existing-matcher** — r111-md-svp-region-prefixes (+8/-24) used fixed-length libc comparisons. The already linked matcher consumes the entire two 11-byte keys including their spaces, with the same short-circuit order. Targets both SRAM strings and repeated length arguments.
8. **r118-md-exception-title-matcher** — r111-md-exception-id-text (+28/-54) used four libc flash comparisons. Reuse existing prefix code for three keys and move the replacement title including its terminator. Keep the full-equality lock-on gate, correction order, checksums and sizes unchanged.
9. **r118-ngp-report-remaining-lines** — r114-ngp-report-static-lines (+10/-138) changed a larger set of report lines. R116 has since changed the warning and status emitters. Only the remaining two RAM literals move to the existing flash println overload (50 bytes including NULs before pooling). Text, number of lines, storage routing and unknown-size handling are preserved.
10. **r118-poke-rom-address-progress** — 8bit-family-setup and r107-read-rom-reset-menus touched setup or menus, not the POKE dump loop. One advancing 32-bit address replaces block-base-plus-index and a second progress counter. Same 524288 ordered reads, 1024 block writes, final progress, CRC and prompt.
11. **r118-sms-single-capacity-picker** — r108-sms-kib-size-options (-14/0) reused menu strings rather than the chooser. Select one table and count before the UI call. Preserve 4/6 choices, invalid-selection behavior, both size formulas and the common UNKNOWN path.
12. **r118-gba-four-byte-cart-id** — Earlier GBA header candidates changed the logo, checksum or output names. This only addresses the four-byte database key. Avoid four absolute byte copies and four stores on empty ID. Preserve embedded zeros, the untouched fifth byte, database lookup and all error paths.
13. **r118-vb-direct-serial-capacity** — r109-vb-serial-groups (-2/0) used group boundaries. r108 interleaved serials and flags in three-byte records; this indexes a separate capacity byte after a two-byte serial scan. Spend 11 flash data bytes over the group table to remove the second lookup loop. Serial words stay contiguous, unknowns and the SRAM side effect stay unchanged.
14. **r118-pc-copy-request-state** — r112-browser-copy-status and r114-browser-discard-partial changed messages or cleanup. The sole caller always sets 1000 ms and initializes the timestamp before SPI setup. Thread the same timestamp and validated 256/512 read size through the synchronous copy. Preserve final progress, wraparound, cancellation, cleanup and checkpoint restoration.
15. **r118-auto-full-short-labels** — r117-auto-name-table-retest (+12/-18) changed only full names. One bounded index handles both full menu comparisons and compact display labels, including invalid IDs. Avoid the separate compact-name switch and the initialized full-name pointer table; no preset or stage transitions change.
16. **r118-pc-frame-payload-crc** — r117-pc-frame-header shared the six-byte header, and r113 trailer trials handled received responses. Share the entire payload loop and trailer. Preserve header CRC seed, low/high CRC order, empty frames, op 22 flush exception, replies, retry profiles and checkpoint boundaries.

## 投入前の検証

- 結果ブランチの台帳 `ef7748fd8911b94110e1ded646f02ad67d798ed6` に対して本番と同じ事前照合を実行。16件すべて計測対象、同一差分0件。台帳には過去の差分識別情報がない記録が1件ある。
- 各候補の親、ツリー、変更ファイル、Config.hを確認。全16案のソースを同時に適用でき、PC回帰テスト150件が成功。依頼ブランチでは採用条件の境界テストを加えた151件が成功。
- ホスト上で元コードと候補を比較。HuCardはミラー候補64組・失敗位置5通り・特殊署名16組の読取順と戻り値、Virtual Boyは全16ビットシリアル値、ポケモンミニは全512 KiBの読取順・出力・進捗が一致した。PC送信は長さ0〜528 BのCRC付きフレーム、BootDumpは全256 IDの正式名・短縮名を比較した。
- カート読取・GPIOとNOPの順序、エラー・ファイル名・CRC・SD/PC保存・単体操作・2M転送の該当経路を確認。実際のFlash・静的RAM、累積採否、HW3・HW5のCIはActionsの結果を参照。
