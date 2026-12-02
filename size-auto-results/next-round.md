# 次回のファーム容量調査

対象は `hw3-flash-off`。実測は Flash **191,788 B**、静的RAM **5,098 B**。[計測Run](https://github.com/fakkuyuu/cartreaderPC/actions/runs/46839146647/attempts/1)
測定した[ソース](https://github.com/fakkuyuu/cartreaderPC/tree/964c2abe47862f32155b3251cd8b61c2ec4308d4/Cart_Reader) の `Cart_Reader` ツリーは `592728c4914ae59c1c0f4f5e013216d183093d80`。次回の共通親には作業ブランチの統合確定コミットを確認して使う。

## チャットに渡す依頼

> CartReaderPCの次回を担当してください。開始前に作業ブランチ experiment/size-reduction-phase2 の先端、現在の依頼とActionsを確認し、先約があればそのRunを報告してください。この資料と候補台帳を出発点に、HW3で実行される箇所をレビューし、16案を同じ確定版から各1ブランチ・1ソースコミットで実装してください。旧案との差と機能維持の根拠を記録し、台帳照合後、完全SHAと実測基準を登録してpush・Actions投入まで1回でお願いします。プロファイルは hw3-flash-off、auto_integrate は true、dry_run は false。Flash・静的RAMがともに増えず一方が減れば採用。Flash増が1〜32 BでRAM減がその2倍以上でも採用。エラー・CRC・ファイル名・SD/PC保存・単体操作・2M転送・GPIO順序・NOPを維持し、機種やビルド設定は変えません。累積Flashは3桁削減を目標にし、実測と区別してください。master反映・実機書込は行わず、計測Runのリンクを返してください。

## 直前の計測から

採用 2/2。単独でFlash増 0件、Flash・RAM同値 0件、単独差分を確定できなかった候補 0件。

- 最大の採用差分 `r122-integrate-crc16`。Flashは単独 -750 B、累積時 -750 B。

リンクの重なりや特殊化があるため、シンボル差は関数別の手掛かりとして読む。[高成績回との比較と再検証](README-next-round.md)。

## 実装を検討する候補

検出48件から15件を表示。数値モデルは命令・データの一部を対象とした仮計算で、採用には独立・累積ビルドの両方が必要。ソース行は各プロファイルの条件分岐を確認する。

### 1. 定数テーブル — crc32High のXOR分解

- 根拠　実表16要素すべてで T[i] = T[i % 4] XOR T[i − i % 4] が一致。
- 変更案　先頭4件と4件おきの4件を別々にPROGMEMに置き、添字の下位・上位で読んでXORする。
- 容量の見込み　Flashの表のみ 64→32 B、32 B減。2回目の読出し・XOR・各展開先のコード代は差し引く。静的RAM直接差0 B。
- 確認事項　元の表の全添字、表の外の補正ビット、最終CRCを比較。ROMダンプ／2M転送では追加読出しの速度も評価。
- [`Cart_Reader/Cart_Reader.ino:523`](https://github.com/fakkuyuu/cartreaderPC/blob/964c2abe47862f32155b3251cd8b61c2ec4308d4/Cart_Reader/Cart_Reader.ino#L523) `crc32High`　`crc32High`
- [`Cart_Reader/Cart_Reader.ino:531`](https://github.com/fakkuyuu/cartreaderPC/blob/964c2abe47862f32155b3251cd8b61c2ec4308d4/Cart_Reader/Cart_Reader.ino#L531) `crc32High`　`pgm_read_dword(crc32High + ((index & 0x7F) >> 3));`
- 類似の過去差分 [`r119-md-packed-size-fix-groups`](https://github.com/fakkuyuu/cartreaderPC/commit/ac6dea325f401a2ae1255af9801ec91a5ce4e41a)。Flash実測は単独 -14 B、累積時 -14 B。この候補の予測値には加算しない。
- 表示した箇所に対応するファイル・関数名の台帳一致は0件。

### 2. 正規化した機械語 — n64Menu 周辺の 8 命令

- 根拠　n64Menu@0x22428, n64Menu@0x22768, readROM_MD@0x2378e, readROM_MD@0x23974。各16 B、独立6か所。命令 lsr ror ror ror cp cpc cpc cpc。
- 変更案　リンク先の演算を照合し、同じ入力・出力を持つ小関数にまとめる。異なる物理レジスタの割付だけを吸収。
- 容量の見込み　CALL 4 B/箇所・RET 2 Bで仮計算するとFlash 54 B減。引数移動・SREG保存・LTOを含まない。
- 確認事項　生きているレジスタとSREGの利用を各アドレス前後で照合。命令列だけを切り出さない。
- [`Cart_Reader/N64.ino:125`](https://github.com/fakkuyuu/cartreaderPC/blob/964c2abe47862f32155b3251cd8b61c2ec4308d4/Cart_Reader/N64.ino#L125) `n64Menu`　`void n64Menu() {`
- [`Cart_Reader/MD.ino:1477`](https://github.com/fakkuyuu/cartreaderPC/blob/964c2abe47862f32155b3251cd8b61c2ec4308d4/Cart_Reader/MD.ino#L1477) `readROM_MD`　`void readROM_MD() {`
- [`Cart_Reader/VBOY.ino:92`](https://github.com/fakkuyuu/cartreaderPC/blob/964c2abe47862f32155b3251cd8b61c2ec4308d4/Cart_Reader/VBOY.ino#L92) `vboyMenu`　`void vboyMenu() {`
- 過去案 `r120-save-verify-error-count`（adopted）。単独 -84/+0 B、累積時 -84/+0 B（Flash/RAM）。The r119 ELF already links the 52-byte showVerificationErrorCount routine. Share only its exact four operations. Preserve pass/fail captions, 32-bit counts and verification state. Previous work: r50 (+152/0)…
- 過去案 `r119-handheld-wait-prompt`（adopted）。単独 -28/+0 B、累積時 -28/+0 B（Flash/RAM）。Use the linked prompt/update/wait sequence at NGP, WS and Virtual Boy UI sites. The existing operations and order are identical. Prior: Previous menu string and geometry trials did not replace these three…

### 3. 既存関数の再利用 — 既にリンク済みの closeAndShowDone

- 根拠　関数全体の3呼出しが引数対応・順序を含め2か所で一致。先頭リンクが既存定義。
- 変更案　一致箇所を closeAndShowDone() 相当の1呼出しに置換。既存定義を再利用する。
- 容量の見込み　各操作が独立CALLなら、呼出命令部分の粗い差は8〜16 B減。インライン・引数準備・末尾呼出しは別途確認。
- 確認事項　引数評価を早めても値が変わらないこと、型・副作用・エラー表示・I/O順を照合。
- [`Cart_Reader/Cart_Reader.ino:3452`](https://github.com/fakkuyuu/cartreaderPC/blob/964c2abe47862f32155b3251cd8b61c2ec4308d4/Cart_Reader/Cart_Reader.ino#L3452) `closeAndShowDone`　`void __attribute__((noinline)) closeAndShowDone() {`
- [`Cart_Reader/VBOY.ino:479`](https://github.com/fakkuyuu/cartreaderPC/blob/964c2abe47862f32155b3251cd8b61c2ec4308d4/Cart_Reader/VBOY.ino#L479) `writeSRAM_VB`　`closeCurrentFile();`
- [`Cart_Reader/WS.ino:536`](https://github.com/fakkuyuu/cartreaderPC/blob/964c2abe47862f32155b3251cd8b61c2ec4308d4/Cart_Reader/WS.ino#L536) `readSRAM_WS`　`closeCurrentFile();`
- 類似の過去差分 [`r120-save-verify-error-count`](https://github.com/fakkuyuu/cartreaderPC/commit/380a46b3fe5bebdf76710a97b1d6885b4843f063)。Flash実測は単独 -84 B、累積時 -84 B。この候補の予測値には加算しない。
- 表示した箇所に対応するファイル・関数名の台帳一致は0件。

### 4. 整数の幅・単位 — getCartInfo_NGP のループ変数 addr

- 根拠　0から28で終了する32ビットの無符号カウンタ。関数内の定数のみELFで確認。
- 変更案　終端値を保持できる uint8_t に狭める。アドレス・オフセット計算が必要な箇所だけ演算前に元の幅に戻す。
- 容量の見込み　カウンタ表現は4→1 B。既に最適化済みならFlash差0 B。ループの命令を比較。
- 確認事項　最終インクリメント、暗黙の整数昇格、乗算オーバーフロー、参照渡し・外部書換えを確認。
- [`Cart_Reader/NGP.ino:126`](https://github.com/fakkuyuu/cartreaderPC/blob/964c2abe47862f32155b3251cd8b61c2ec4308d4/Cart_Reader/NGP.ino#L126) `getCartInfo_NGP`　`for (uint32_t addr = 0; addr < 28; addr++)`
- 類似の過去差分 [`r120-pce-capacity-in-sixteens`](https://github.com/fakkuyuu/cartreaderPC/commit/8da76f604b8c475bde1284d5776074d1e09c7a3c)。Flash実測は単独 -48 B、累積時 -48 B。この候補の予測値には加算しない。
- 過去案 `r120-ngp-numeric-app-id`（adopted）。単独 -60/+0 B、累積時 -60/+0 B（Flash/RAM）。Round119 disassembly at 0x1cce6 and 0x1ccf4 reads 0x20 then 0x21. Keep those reads explicit, preserve the three exceptions and NUL at cartID[4]. Previous work: r112 matched four text digits after snprintf.…
- 過去案 `r117-ngp-license-selected-prefix`（adopted）。単独 -4/+0 B、累積時 -4/+0 B（Flash/RAM）。Select one of the two NGP license prefixes from its first byte and compare the common suffix once; preserve both complete 28-byte accepted signatures. The two leading characters are disjoint; choosing a prefix…

### 5. レジスタ退避 — gbMenu の入口と復帰

- 根拠　0x229feで r4, r5, r6, r7, r10, r11, r12, r13, r14, r15, r16, r17, r28, r29 のpushと逆順popを確認。呼出先に chooseFlashMenuOption, resetArduino, display_Clear。
- 変更案　下記の幅広ローカルが呼出しをまたぐか確認し、生存区間を絞る。独立した低頻度分岐にのみ必要な値は、その分岐内で計算する案を比較。
- 容量の見込み　確認した1組の入口・出口は56 B。1ペア消えれば直接4 B、残るペア・新規呼出しのため純減は未定。
- 確認事項　時間依存のGPIO・NOPは動かさず、各return・エラー分岐と共通プロローグへの切替を再計測。
- [`Cart_Reader/GB.ino:500`](https://github.com/fakkuyuu/cartreaderPC/blob/964c2abe47862f32155b3251cd8b61c2ec4308d4/Cart_Reader/GB.ino#L500) `gbMenu`　`void gbMenu() {`
- [`Cart_Reader/GB.ino:539`](https://github.com/fakkuyuu/cartreaderPC/blob/964c2abe47862f32155b3251cd8b61c2ec4308d4/Cart_Reader/GB.ino#L539) `gbMenu`　`unsigned long wrErrors = verifySRAM_GB();`
- 類似の過去差分 [`r116-ngp-status-suffix`](https://github.com/fakkuyuu/cartreaderPC/commit/c3a066fb55f88a75d1c2ed6e9603aa718bda38c2)。Flash実測は単独 +0 B、累積時 -70 B。この候補の予測値には加算しない。
- 表示した箇所に対応するファイル・関数名の台帳一致は0件。

### 6. 定数テーブル — crcByteHigh のXOR分解

- 根拠　実表16要素すべてで T[i] = T[i % 4] XOR T[i − i % 4] が一致。
- 変更案　先頭4件と4件おきの4件を別々にPROGMEMに置き、添字の下位・上位で読んでXORする。
- 容量の見込み　Flashの表のみ 32→16 B、16 B減。2回目の読出し・XOR・各展開先のコード代は差し引く。静的RAM直接差0 B。
- 確認事項　元の表の全添字、表の外の補正ビット、最終CRCを比較。ROMダンプ／2M転送では追加読出しの速度も評価。
- [`Cart_Reader/PcStorage.cpp:117`](https://github.com/fakkuyuu/cartreaderPC/blob/964c2abe47862f32155b3251cd8b61c2ec4308d4/Cart_Reader/PcStorage.cpp#L117) `crcByteHigh`　`crcByteHigh`
- [`Cart_Reader/PcStorage.cpp:124`](https://github.com/fakkuyuu/cartreaderPC/blob/964c2abe47862f32155b3251cd8b61c2ec4308d4/Cart_Reader/PcStorage.cpp#L124) `crcByteHigh`　`pgm_read_word(crcByteHigh + (index >> 4));`
- 類似の過去差分 [`r119-md-packed-size-fix-groups`](https://github.com/fakkuyuu/cartreaderPC/commit/ac6dea325f401a2ae1255af9801ec91a5ce4e41a)。Flash実測は単独 -14 B、累積時 -14 B。この候補の予測値には加算しない。
- 表示した箇所に対応するファイル・関数名の台帳一致は0件。

### 7. 正規化した機械語 — showSizeP21_SMS 周辺の 8 命令

- 根拠　showSizeP21_SMS@0xc80c, readAndShowFlashFileSize_N64@0x10416, getCartInfo_MD@0x1c27c, getCartInfo_MD@0x1c688。各16 B、独立6か所。命令 mov mov mov ldi lsr ror ror lsr。
- 変更案　リンク先の演算を照合し、同じ入力・出力を持つ小関数にまとめる。異なる物理レジスタの割付だけを吸収。
- 容量の見込み　CALL 4 B/箇所・RET 2 Bで仮計算するとFlash 54 B減。引数移動・SREG保存・LTOを含まない。
- 確認事項　生きているレジスタとSREGの利用を各アドレス前後で照合。命令列だけを切り出さない。
- [`Cart_Reader/SMS.ino:321`](https://github.com/fakkuyuu/cartreaderPC/blob/964c2abe47862f32155b3251cd8b61c2ec4308d4/Cart_Reader/SMS.ino#L321) `showSizeP21_SMS`　`static void showSizeP21_SMS() {`
- [`Cart_Reader/N64.ino:3907`](https://github.com/fakkuyuu/cartreaderPC/blob/964c2abe47862f32155b3251cd8b61c2ec4308d4/Cart_Reader/N64.ino#L3907) `readAndShowFlashFileSize_N64`　`static void readAndShowFlashFileSize_N64() {`
- [`Cart_Reader/MD.ino:961`](https://github.com/fakkuyuu/cartreaderPC/blob/964c2abe47862f32155b3251cd8b61c2ec4308d4/Cart_Reader/MD.ino#L961) `getCartInfo_MD`　`void getCartInfo_MD() {`
- [`Cart_Reader/VBOY.ino:290`](https://github.com/fakkuyuu/cartreaderPC/blob/964c2abe47862f32155b3251cd8b61c2ec4308d4/Cart_Reader/VBOY.ino#L290) `getCartInfo_VB`　`void getCartInfo_VB() {`
- 過去案 `r120-md-lockon-entry-and-sonic2`（rejected）。単独 +6/-14 B、累積時 +8/-14 B（Flash/RAM）。The base ID is exactly 14 bytes with a guaranteed NUL at 14. Test its checksum first and preserve the 13-byte Sonic 2 prefix, revision bounds and bank command. Previous work: r117 moved Sonic 1/3 keys, r118…
- 過去案 `r120-md-shared-checksum-and-plus`（adopted）。単独 -18/+0 B、累積時 -18/+0 B（Flash/RAM）。Use the existing padded 16-bit renderer and one flash separator for four sites. Preserve all mode guards, capitalized hex digits, three independent totals and output order. Previous work: md-checksum-display…

### 8. 既存関数の再利用 — 既にリンク済みの showPathEllipsisAndUpdate

- 根拠　関数全体の3呼出しが引数対応・順序を含め1か所で一致。先頭リンクが既存定義。
- 変更案　一致箇所を showPathEllipsisAndUpdate() 相当の1呼出しに置換。既存定義を再利用する。
- 容量の見込み　各操作が独立CALLなら、呼出命令部分の粗い差は4〜8 B減。インライン・引数準備・末尾呼出しは別途確認。
- 確認事項　引数評価を早めても値が変わらないこと、型・副作用・エラー表示・I/O順を照合。
- [`Cart_Reader/Cart_Reader.ino:3351`](https://github.com/fakkuyuu/cartreaderPC/blob/964c2abe47862f32155b3251cd8b61c2ec4308d4/Cart_Reader/Cart_Reader.ino#L3351) `showPathEllipsisAndUpdate`　`void __attribute__((noinline)) showPathEllipsisAndUpdate() {`
- [`Cart_Reader/WS.ino:586`](https://github.com/fakkuyuu/cartreaderPC/blob/964c2abe47862f32155b3251cd8b61c2ec4308d4/Cart_Reader/WS.ino#L586) `showFileProgressP18_WS`　`print_Msg(filePath);`
- 類似の過去差分 [`r120-save-verify-error-count`](https://github.com/fakkuyuu/cartreaderPC/commit/380a46b3fe5bebdf76710a97b1d6885b4843f063)。Flash実測は単独 -84 B、累積時 -84 B。この候補の予測値には加算しない。
- 過去案 `r121-ws-println-display-update`（rejected）。単独 +4/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Share four WS flash-string println/display_Update pairs. Include a forward declaration for the setup_WS call; preserve message text, operation order, write/erase sequencing and surrounding file-close behavior.

### 9. 整数の幅・単位 — getCartInfo_NGP のループ変数 i

- 根拠　0から17で終了する32ビットの無符号カウンタ。関数内の定数のみELFで確認。
- 変更案　終端値を保持できる uint8_t に狭める。アドレス・オフセット計算が必要な箇所だけ演算前に元の幅に戻す。
- 容量の見込み　カウンタ表現は4→1 B。既に最適化済みならFlash差0 B。ループの命令を比較。
- 確認事項　最終インクリメント、暗黙の整数昇格、乗算オーバーフロー、参照渡し・外部書換えを確認。
- [`Cart_Reader/NGP.ino:148`](https://github.com/fakkuyuu/cartreaderPC/blob/964c2abe47862f32155b3251cd8b61c2ec4308d4/Cart_Reader/NGP.ino#L148) `getCartInfo_NGP`　`for (uint32_t i = 0; i < 17; i++) {`
- 類似の過去差分 [`r120-pce-capacity-in-sixteens`](https://github.com/fakkuyuu/cartreaderPC/commit/8da76f604b8c475bde1284d5776074d1e09c7a3c)。Flash実測は単独 -48 B、累積時 -48 B。この候補の予測値には加算しない。
- 過去案 `r120-ngp-numeric-app-id`（adopted）。単独 -60/+0 B、累積時 -60/+0 B（Flash/RAM）。Round119 disassembly at 0x1cce6 and 0x1ccf4 reads 0x20 then 0x21. Keep those reads explicit, preserve the three exceptions and NUL at cartID[4]. Previous work: r112 matched four text digits after snprintf.…
- 過去案 `r117-ngp-license-selected-prefix`（adopted）。単独 -4/+0 B、累積時 -4/+0 B（Flash/RAM）。Select one of the two NGP license prefixes from its first byte and compare the common suffix once; preserve both complete 28-byte accepted signatures. The two leading characters are disjoint; choosing a prefix…

### 10. レジスタ退避 — read_rom_PCE の入口と復帰

- 根拠　0x28d4eで r4, r5, r6, r7, r10, r11, r12, r13, r14, r15, r16, r17, r28, r29 のpushと逆順popを確認。呼出先に display_Clear, pin_read_write_PCE, read_byte_PCE。
- 変更案　下記の幅広ローカルが呼出しをまたぐか確認し、生存区間を絞る。独立した低頻度分岐にのみ必要な値は、その分岐内で計算する案を比較。
- 容量の見込み　確認した1組の入口・出口は56 B。1ペア消えれば直接4 B、残るペア・新規呼出しのため純減は未定。
- 確認事項　時間依存のGPIO・NOPは動かさず、各return・エラー分岐と共通プロローグへの切替を再計測。
- [`Cart_Reader/PCE.ino:692`](https://github.com/fakkuyuu/cartreaderPC/blob/964c2abe47862f32155b3251cd8b61c2ec4308d4/Cart_Reader/PCE.ino#L692) `read_rom_PCE`　`void read_rom_PCE(void) {`
- [`Cart_Reader/PCE.ino:693`](https://github.com/fakkuyuu/cartreaderPC/blob/964c2abe47862f32155b3251cd8b61c2ec4308d4/Cart_Reader/PCE.ino#L693) `read_rom_PCE`　`uint32_t rom_size;`
- [`Cart_Reader/PCE.ino:694`](https://github.com/fakkuyuu/cartreaderPC/blob/964c2abe47862f32155b3251cd8b61c2ec4308d4/Cart_Reader/PCE.ino#L694) `read_rom_PCE`　`uint32_t processed_size = 0;`
- 類似の過去差分 [`r116-ngp-status-suffix`](https://github.com/fakkuyuu/cartreaderPC/commit/c3a066fb55f88a75d1c2ed6e9603aa718bda38c2)。Flash実測は単独 +0 B、累積時 -70 B。この候補の予測値には加算しない。
- 過去案 `r103-rom-size-byte-cache`（rejected）。単独 +0/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Calculate selected ROM byte size once for all read segments and progress.
- 過去案 `r100-pce-dump-open`（independent_improvement）。単独 -6/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Share the dump file open, failure handling and bus setup sequence.

### 11. 定数テーブル — crcByteLow のXOR分解

- 根拠　実表16要素すべてで T[i] = T[i % 4] XOR T[i − i % 4] が一致。
- 変更案　先頭4件と4件おきの4件を別々にPROGMEMに置き、添字の下位・上位で読んでXORする。
- 容量の見込み　Flashの表のみ 32→16 B、16 B減。2回目の読出し・XOR・各展開先のコード代は差し引く。静的RAM直接差0 B。
- 確認事項　元の表の全添字、表の外の補正ビット、最終CRCを比較。ROMダンプ／2M転送では追加読出しの速度も評価。
- [`Cart_Reader/PcStorage.cpp:113`](https://github.com/fakkuyuu/cartreaderPC/blob/964c2abe47862f32155b3251cd8b61c2ec4308d4/Cart_Reader/PcStorage.cpp#L113) `crcByteLow`　`crcByteLow`
- [`Cart_Reader/PcStorage.cpp:123`](https://github.com/fakkuyuu/cartreaderPC/blob/964c2abe47862f32155b3251cd8b61c2ec4308d4/Cart_Reader/PcStorage.cpp#L123) `crcByteLow`　`return (uint16_t)(c << 8) ^ pgm_read_word(crcByteLow + (index & 15)) ^`
- 類似の過去差分 [`r119-md-packed-size-fix-groups`](https://github.com/fakkuyuu/cartreaderPC/commit/ac6dea325f401a2ae1255af9801ec91a5ce4e41a)。Flash実測は単独 -14 B、累積時 -14 B。この候補の予測値には加算しない。
- 表示した箇所に対応するファイル・関数名の台帳一致は0件。

### 12. 正規化した機械語 — verifyCRC 周辺の 8 命令

- 根拠　verifyCRC@0x26fba, writeMPK@0x27348, n64ControllerMenu@0x2756a, n64ControllerMenu@0x27914。各16 B、独立4か所。命令 adc adc ldi ldi ldi ldi movw movw。
- 変更案　リンク先の演算を照合し、同じ入力・出力を持つ小関数にまとめる。異なる物理レジスタの割付だけを吸収。
- 容量の見込み　CALL 4 B/箇所・RET 2 Bで仮計算するとFlash 30 B減。引数移動・SREG保存・LTOを含まない。
- 確認事項　生きているレジスタとSREGの利用を各アドレス前後で照合。命令列だけを切り出さない。
- [`Cart_Reader/N64.ino:1674`](https://github.com/fakkuyuu/cartreaderPC/blob/964c2abe47862f32155b3251cd8b61c2ec4308d4/Cart_Reader/N64.ino#L1674) `verifyCRC`　`void verifyCRC() {`
- [`Cart_Reader/N64.ino:1811`](https://github.com/fakkuyuu/cartreaderPC/blob/964c2abe47862f32155b3251cd8b61c2ec4308d4/Cart_Reader/N64.ino#L1811) `writeMPK`　`void writeMPK() {`
- [`Cart_Reader/N64.ino:186`](https://github.com/fakkuyuu/cartreaderPC/blob/964c2abe47862f32155b3251cd8b61c2ec4308d4/Cart_Reader/N64.ino#L186) `n64ControllerMenu`　`void n64ControllerMenu() {`
- 過去案 `r102-n64-mpk-close`（rejected）。単独 +60/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Share identical controller pak progress update and file-close sequence.
- 過去案 `r100-n64-mpk-progress`（independent_rejected）。単独 +18/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Share Controller Pak progress updates with the same local counter and 0x7FFF limit.

### 13. 既存関数の再利用 — 既にリンク済みの showSavingFolderLine

- 根拠　関数全体の3呼出しが引数対応・順序を含め1か所で一致。先頭リンクが既存定義。
- 変更案　一致箇所を showSavingFolderLine() 相当の1呼出しに置換。既存定義を再利用する。
- 容量の見込み　各操作が独立CALLなら、呼出命令部分の粗い差は4〜8 B減。インライン・引数準備・末尾呼出しは別途確認。
- 確認事項　引数評価を早めても値が変わらないこと、型・副作用・エラー表示・I/O順を照合。
- [`Cart_Reader/Cart_Reader.ino:3368`](https://github.com/fakkuyuu/cartreaderPC/blob/964c2abe47862f32155b3251cd8b61c2ec4308d4/Cart_Reader/Cart_Reader.ino#L3368) `showSavingFolderLine`　`void __attribute__((noinline)) showSavingFolderLine() {`
- [`Cart_Reader/MSX.ino:683`](https://github.com/fakkuyuu/cartreaderPC/blob/964c2abe47862f32155b3251cd8b61c2ec4308d4/Cart_Reader/MSX.ino#L683) `readRAM_MSX`　`print_STR(saving_to_STR, 0);`
- 類似の過去差分 [`r120-save-verify-error-count`](https://github.com/fakkuyuu/cartreaderPC/commit/380a46b3fe5bebdf76710a97b1d6885b4843f063)。Flash実測は単独 -84 B、累積時 -84 B。この候補の予測値には加算しない。
- 過去案 `r117-msx-save-name-formatter`（adopted）。単独 -12/+0 B、累積時 -12/+0 B（Flash/RAM）。Use the established title.extension formatter for MSX SRAM filenames while leaving directory creation, failure handling, mapper operations and file closing in place. Replace two string operations with one…
- 過去案 `r115-msx-sram-path-constants`（rejected）。単独 +26/-12 B、累積時 未計測/未計測 B（Flash/RAM）。Move the RAM directory format and SRAM extension into program memory while preserving the original path construction.

### 14. 整数の幅・単位 — processSramReadR58_WS のループ変数 w

- 根拠　0から512で終了する32ビットの無符号カウンタ。関数本体をELFで確認。
- 変更案　終端値を保持できる uint16_t に狭める。アドレス・オフセット計算が必要な箇所だけ演算前に元の幅に戻す。
- 容量の見込み　カウンタ表現は4→2 B。既に最適化済みならFlash差0 B。ループの命令を比較。
- 確認事項　最終インクリメント、暗黙の整数昇格、乗算オーバーフロー、参照渡し・外部書換えを確認。
- [`Cart_Reader/WS.ino:499`](https://github.com/fakkuyuu/cartreaderPC/blob/964c2abe47862f32155b3251cd8b61c2ec4308d4/Cart_Reader/WS.ino#L499) `processSramReadR58_WS`　`for (uint32_t w = 0; w < 512; w++) {`
- 類似の過去差分 [`r120-pce-capacity-in-sixteens`](https://github.com/fakkuyuu/cartreaderPC/commit/8da76f604b8c475bde1284d5776074d1e09c7a3c)。Flash実測は単独 -48 B、累積時 -48 B。この候補の予測値には加算しない。
- 表示した箇所に対応するファイル・関数名の台帳一致は0件。

### 15. レジスタ退避 — readRomBanks_SNES の入口と復帰

- 根拠　0x2ab02で r8, r9, r10, r11, r14, r15, r16, r17, r28, r29 のpushと逆順popを確認。呼出先に startProgressBar, blinkLED。
- 変更案　下記の幅広ローカルが呼出しをまたぐか確認し、生存区間を絞る。独立した低頻度分岐にのみ必要な値は、その分岐内で計算する案を比較。
- 容量の見込み　確認した1組の入口・出口は40 B。1ペア消えれば直接4 B、残るペア・新規呼出しのため純減は未定。
- 確認事項　時間依存のGPIO・NOPは動かさず、各return・エラー分岐と共通プロローグへの切替を再計測。
- [`Cart_Reader/SNES.ino:710`](https://github.com/fakkuyuu/cartreaderPC/blob/964c2abe47862f32155b3251cd8b61c2ec4308d4/Cart_Reader/SNES.ino#L710) `readRomBanks_SNES`　`static void readRomBanks_SNES(unsigned int start, unsigned int total, FsFile* file, uint16_t initialAddress) {`
- [`Cart_Reader/SNES.ino:715`](https://github.com/fakkuyuu/cartreaderPC/blob/964c2abe47862f32155b3251cd8b61c2ec4308d4/Cart_Reader/SNES.ino#L715) `readRomBanks_SNES`　`uint32_t processedProgressBar = 0;`
- [`Cart_Reader/SNES.ino:716`](https://github.com/fakkuyuu/cartreaderPC/blob/964c2abe47862f32155b3251cd8b61c2ec4308d4/Cart_Reader/SNES.ino#L716) `readRomBanks_SNES`　`uint32_t totalProgressBar = (uint32_t)(total - start) * 1024;`
- 類似の過去差分 [`r116-ngp-status-suffix`](https://github.com/fakkuyuu/cartreaderPC/commit/c3a066fb55f88a75d1c2ed6e9603aa718bda38c2)。Flash実測は単独 +0 B、累積時 -70 B。この候補の予測値には加算しない。
- 表示した箇所に対応するファイル・関数名の台帳一致は0件。

## ELFで調べる箇所

静的RAM上位のシンボル（サイズは実測、削減可能量は未評価）。

- `buf.198` 1024 B（`b`）
- `sd` 634 B（`b`）
- `sdBuffer` 512 B（`b`）
- `Serial` 157 B（`b`）
- `PcConsole` 143 B（`b`）
- `menuOptions` 140 B（`b`）
- `clockgen` 135 B（`b`）
- `filePath` 132 B（`b`）

Flash側の大きいシンボル。リンク済みコードと定数を含む。

- `_Z7readPRGb` 7142 B（`t`）
- `_Z7readCHRb` 4004 B（`t`）
- `_Z7gbxMenuv` 3894 B（`t`）
- `_ZL20handlePcMenuInputR82chRbRh` 3610 B（`t`）
- `_Z7gbaMenuv` 3094 B（`t`）
- `_Z7nesMenuv` 2838 B（`t`）
- `_Z14getCartInfo_MDv` 2792 B（`t`）
- `_Z6gbMenuv` 2738 B（`t`）

完全一致の機械語列は1件。呼出しの仮定を置いた推定上位を示す。

- 推定 2 B、12 B × 2か所。`writeSdBufferBlock()` @ 0x14748、`readSdBufferBlock()` @ 0x15e00

照合した台帳は1,087件。候補の完全差分IDが未確定の履歴は1件。投入時に現行台帳で正式な事前照合を行う。
