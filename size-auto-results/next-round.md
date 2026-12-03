# 次回のファーム容量調査

対象は `hw3-flash-off`。実測は Flash **188,522 B**、静的RAM **5,008 B**。[計測Run](https://github.com/fakkuyuu/cartreaderPC/actions/runs/47006184258/attempts/1)
測定した[ソース](https://github.com/fakkuyuu/cartreaderPC/tree/92833ad999830699d9f8be10e733fa204c138862/Cart_Reader) の `Cart_Reader` ツリーは `6c0bca7bd00a0413864d0a415aaf3311d04bfcd9`。次回の共通親には作業ブランチの統合確定コミットを確認して使う。

## チャットに渡す依頼

> CartReaderPCの次回を担当してください。開始前に作業ブランチ experiment/size-reduction-phase2 の先端、現在の依頼とActionsを確認し、先約があればそのRunを報告してください。この資料と候補台帳を出発点に、HW3で実行される箇所をレビューし、16案を同じ確定版から各1ブランチ・1ソースコミットで実装してください。旧案との差と機能維持の根拠を記録し、台帳照合後、完全SHAと実測基準を登録してpush・Actions投入まで1回でお願いします。プロファイルは hw3-flash-off、auto_integrate は true、dry_run は false。Flash・静的RAMがともに増えず一方が減れば採用。Flash増が1〜32 BでRAM減がその2倍以上でも採用。エラー・CRC・ファイル名・SD/PC保存・単体操作・2M転送・GPIO順序・NOPを維持し、機種やビルド設定は変えません。累積Flashは3桁削減を目標にし、実測と区別してください。master反映・実機書込は行わず、計測Runのリンクを返してください。

## 直前の計測から

採用 12/16。単独でFlash増 4件、Flash・RAM同値 0件、単独差分を確定できなかった候補 0件。

- 最大の採用差分 `r128-pc-retry-frame-single-runtime`。Flashは単独 -594 B、累積時 -594 B。
- `r128-nes-mapper-block-packed` 単独Flash +82 B。 新しく出現したコードシンボル `_ZL18mapperRowForIdR128j` 86 B、`_ZL18mapperNumberAtR128h` 52 B、`_ZL19mapperBlockEndsR128` 32 B。 縮小側の最大シンボル `_ZL7mapsize` -196 B。
- `r128-nes-mapper45-paired-prg-loop` 単独Flash +48 B。
- `r128-crc32-eight-nibble-table` 単独Flash +36 B。 縮小側の最大シンボル `_ZL11crc32Nibble` -32 B。

リンクの重なりや特殊化があるため、シンボル差は関数別の手掛かりとして読む。[高成績回との比較と再検証](README-next-round.md)。

## 実装を検討する候補

検出38件から11件を表示。数値モデルは命令・データの一部を対象とした仮計算で、採用には独立・累積ビルドの両方が必要。ソース行は各プロファイルの条件分岐を確認する。

### 1. 定数テーブル — crc32Nibble のXOR分解

- 根拠　実表16要素すべてで T[i] = T[i % 4] XOR T[i − i % 4] が一致。
- 変更案　先頭4件と4件おきの4件を別々にPROGMEMに置き、添字の下位・上位で読んでXORする。
- 容量の見込み　Flashの表のみ 64→32 B、32 B減。2回目の読出し・XOR・各展開先のコード代は差し引く。静的RAM直接差0 B。
- 確認事項　元の表の全添字、表の外の補正ビット、最終CRCを比較。ROMダンプ／2M転送では追加読出しの速度も評価。
- [`Cart_Reader/Cart_Reader.ino:521`](https://github.com/fakkuyuu/cartreaderPC/blob/92833ad999830699d9f8be10e733fa204c138862/Cart_Reader/Cart_Reader.ino#L521) `crc32Nibble`　`crc32Nibble`
- [`Cart_Reader/Cart_Reader.ino:528`](https://github.com/fakkuyuu/cartreaderPC/blob/92833ad999830699d9f8be10e733fa204c138862/Cart_Reader/Cart_Reader.ino#L528) `crc32Nibble`　`const uint32_t low = pgm_read_dword(crc32Nibble + (index & 15));`
- [`Cart_Reader/Cart_Reader.ino:529`](https://github.com/fakkuyuu/cartreaderPC/blob/92833ad999830699d9f8be10e733fa204c138862/Cart_Reader/Cart_Reader.ino#L529) `crc32Nibble`　`return (crc >> 8) ^ (low >> 4) ^ pgm_read_dword(crc32Nibble + ((uint8_t(low) ^ (index >> 4)) & 15));`
- 類似の過去差分 [`r119-md-packed-size-fix-groups`](https://github.com/fakkuyuu/cartreaderPC/commit/ac6dea325f401a2ae1255af9801ec91a5ce4e41a)。Flash実測は単独 -14 B、累積時 -14 B。この候補の予測値には加算しない。
- 表示した箇所に対応するファイル・関数名の台帳一致は0件。

### 2. 正規化した機械語 — n64Menu 周辺の 8 命令

- 根拠　n64Menu@0x21e0a, n64Menu@0x2214a, readROM_MD@0x23006, readROM_MD@0x23178。各16 B、独立6か所。命令 lsr ror ror ror cp cpc cpc cpc。
- 変更案　リンク先の演算を照合し、同じ入力・出力を持つ小関数にまとめる。異なる物理レジスタの割付だけを吸収。
- 容量の見込み　CALL 4 B/箇所・RET 2 Bで仮計算するとFlash 54 B減。引数移動・SREG保存・LTOを含まない。
- 確認事項　生きているレジスタとSREGの利用を各アドレス前後で照合。命令列だけを切り出さない。
- [`Cart_Reader/N64.ino:125`](https://github.com/fakkuyuu/cartreaderPC/blob/92833ad999830699d9f8be10e733fa204c138862/Cart_Reader/N64.ino#L125) `n64Menu`　`void n64Menu() {`
- [`Cart_Reader/MD.ino:1465`](https://github.com/fakkuyuu/cartreaderPC/blob/92833ad999830699d9f8be10e733fa204c138862/Cart_Reader/MD.ino#L1465) `readROM_MD`　`void readROM_MD() {`
- [`Cart_Reader/VBOY.ino:92`](https://github.com/fakkuyuu/cartreaderPC/blob/92833ad999830699d9f8be10e733fa204c138862/Cart_Reader/VBOY.ino#L92) `vboyMenu`　`void vboyMenu() {`
- 過去案 `r128-md-standalone-single-word-reader`（adopted）。単独 -160/+0 B、累積時 -168/+0 B（Flash/RAM）。Replace duplicated always-inline checksum/no-checksum readers with one out-of-line word reader, discarding the checksum for the first 256 header words. Preserve bus reads, byte order, NOPs, SD writes and…
- 過去案 `r124-md-ssf2-boundary-arithmetic`（adopted）。単独 -114/+0 B、累積時 -114/+0 B（Flash/RAM）。Replace eleven exact boundary branches with aligned range arithmetic. 15,361 block positions checked; pair-register arguments and offsets match. Keep write-before-offset order. R60 shared pair writes only.

### 3. 既存関数の再利用 — 既にリンク済みの showPathEllipsisAndUpdate

- 根拠　関数全体の3呼出しが引数対応・順序を含め1か所で一致。先頭リンクが既存定義。
- 変更案　一致箇所を showPathEllipsisAndUpdate() 相当の1呼出しに置換。既存定義を再利用する。
- 容量の見込み　各操作が独立CALLなら、呼出命令部分の粗い差は4〜8 B減。インライン・引数準備・末尾呼出しは別途確認。
- 確認事項　引数評価を早めても値が変わらないこと、型・副作用・エラー表示・I/O順を照合。
- [`Cart_Reader/Cart_Reader.ino:3355`](https://github.com/fakkuyuu/cartreaderPC/blob/92833ad999830699d9f8be10e733fa204c138862/Cart_Reader/Cart_Reader.ino#L3355) `showPathEllipsisAndUpdate`　`void __attribute__((noinline)) showPathEllipsisAndUpdate() {`
- [`Cart_Reader/WS.ino:581`](https://github.com/fakkuyuu/cartreaderPC/blob/92833ad999830699d9f8be10e733fa204c138862/Cart_Reader/WS.ino#L581) `showFileProgressP18_WS`　`print_Msg(filePath);`
- 類似の過去差分 [`r120-save-verify-error-count`](https://github.com/fakkuyuu/cartreaderPC/commit/380a46b3fe5bebdf76710a97b1d6885b4843f063)。Flash実測は単独 -84 B、累積時 -84 B。この候補の予測値には加算しない。
- 過去案 `r123-ws-existing-path-progress`（rejected）。単独 +0/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Delete duplicate WS helper and call existing linked showPathEllipsisAndUpdate twice; same path, ellipsis, update. Unlike rejected R121 WS println/update, no new helper or arguments.
- 過去案 `r121-ws-println-display-update`（rejected）。単独 +4/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Share four WS flash-string println/display_Update pairs. Include a forward declaration for the setup_WS call; preserve message text, operation order, write/erase sequencing and surrounding file-close behavior.

### 4. 整数の幅・単位 — getCartInfo_NGP のループ変数 addr

- 根拠　0から28で終了する32ビットの無符号カウンタ。関数内の定数のみELFで確認。
- 変更案　終端値を保持できる uint8_t に狭める。アドレス・オフセット計算が必要な箇所だけ演算前に元の幅に戻す。
- 容量の見込み　カウンタ表現は4→1 B。既に最適化済みならFlash差0 B。ループの命令を比較。
- 確認事項　最終インクリメント、暗黙の整数昇格、乗算オーバーフロー、参照渡し・外部書換えを確認。
- [`Cart_Reader/NGP.ino:124`](https://github.com/fakkuyuu/cartreaderPC/blob/92833ad999830699d9f8be10e733fa204c138862/Cart_Reader/NGP.ino#L124) `getCartInfo_NGP`　`for (uint32_t addr = 0; addr < 28; addr++)`
- 類似の過去差分 [`r120-pce-capacity-in-sixteens`](https://github.com/fakkuyuu/cartreaderPC/commit/8da76f604b8c475bde1284d5776074d1e09c7a3c)。Flash実測は単独 -48 B、累積時 -48 B。この候補の予測値には加算しない。
- 過去案 `r120-ngp-numeric-app-id`（adopted）。単独 -60/+0 B、累積時 -60/+0 B（Flash/RAM）。Round119 disassembly at 0x1cce6 and 0x1ccf4 reads 0x20 then 0x21. Keep those reads explicit, preserve the three exceptions and NUL at cartID[4]. Previous work: r112 matched four text digits after snprintf.…
- 過去案 `r117-ngp-license-selected-prefix`（adopted）。単独 -4/+0 B、累積時 -4/+0 B（Flash/RAM）。Select one of the two NGP license prefixes from its first byte and compare the common suffix once; preserve both complete 28-byte accepted signatures. The two leading characters are disjoint; choosing a prefix…

### 5. レジスタ退避 — gbMenu の入口と復帰

- 根拠　0x223e0で r4, r5, r6, r7, r10, r11, r12, r13, r14, r15, r16, r17, r28, r29 のpushと逆順popを確認。呼出先に chooseFlashMenuOption, resetArduino, display_Clear。
- 変更案　下記の幅広ローカルが呼出しをまたぐか確認し、生存区間を絞る。独立した低頻度分岐にのみ必要な値は、その分岐内で計算する案を比較。
- 容量の見込み　確認した1組の入口・出口は56 B。1ペア消えれば直接4 B、残るペア・新規呼出しのため純減は未定。
- 確認事項　時間依存のGPIO・NOPは動かさず、各return・エラー分岐と共通プロローグへの切替を再計測。
- [`Cart_Reader/GB.ino:498`](https://github.com/fakkuyuu/cartreaderPC/blob/92833ad999830699d9f8be10e733fa204c138862/Cart_Reader/GB.ino#L498) `gbMenu`　`void gbMenu() {`
- [`Cart_Reader/GB.ino:537`](https://github.com/fakkuyuu/cartreaderPC/blob/92833ad999830699d9f8be10e733fa204c138862/Cart_Reader/GB.ino#L537) `gbMenu`　`unsigned long wrErrors = verifySRAM_GB();`
- 類似の過去差分 [`r116-ngp-status-suffix`](https://github.com/fakkuyuu/cartreaderPC/commit/c3a066fb55f88a75d1c2ed6e9603aa718bda38c2)。Flash実測は単独 +0 B、累積時 -70 B。この候補の予測値には加算しない。
- 表示した箇所に対応するファイル・関数名の台帳一致は0件。

### 6. 正規化した機械語 — showSizeP21_SMS 周辺の 8 命令

- 根拠　showSizeP21_SMS@0xc518, readAndShowFlashFileSize_N64@0x1011a, getCartInfo_MD@0x1c36c, getCartInfo_MD@0x1c6ae。各16 B、独立6か所。命令 mov mov mov ldi lsr ror ror lsr。
- 変更案　リンク先の演算を照合し、同じ入力・出力を持つ小関数にまとめる。異なる物理レジスタの割付だけを吸収。
- 容量の見込み　CALL 4 B/箇所・RET 2 Bで仮計算するとFlash 54 B減。引数移動・SREG保存・LTOを含まない。
- 確認事項　生きているレジスタとSREGの利用を各アドレス前後で照合。命令列だけを切り出さない。
- [`Cart_Reader/SMS.ino:321`](https://github.com/fakkuyuu/cartreaderPC/blob/92833ad999830699d9f8be10e733fa204c138862/Cart_Reader/SMS.ino#L321) `showSizeP21_SMS`　`static void showSizeP21_SMS() {`
- [`Cart_Reader/N64.ino:3862`](https://github.com/fakkuyuu/cartreaderPC/blob/92833ad999830699d9f8be10e733fa204c138862/Cart_Reader/N64.ino#L3862) `readAndShowFlashFileSize_N64`　`static void readAndShowFlashFileSize_N64() {`
- [`Cart_Reader/MD.ino:959`](https://github.com/fakkuyuu/cartreaderPC/blob/92833ad999830699d9f8be10e733fa204c138862/Cart_Reader/MD.ino#L959) `getCartInfo_MD`　`void getCartInfo_MD() {`
- [`Cart_Reader/VBOY.ino:290`](https://github.com/fakkuyuu/cartreaderPC/blob/92833ad999830699d9f8be10e733fa204c138862/Cart_Reader/VBOY.ino#L290) `getCartInfo_VB`　`void getCartInfo_VB() {`
- 過去案 `r126-md-sram-geometry-conflict-resolved`（adopted）。単独 -20/+0 B、累積時 -20/+0 B（Flash/RAM）。Resolve round125 pending_conflict against the adopted shared header reads, preserving reads and all branch/error gates. Rework span expression and explicit recognized-type guard. Checked recognized bases with…
- 過去案 `r126-existing-header-keys-to-progmem`（adopted）。単独 +14/-38 B、累積時 +14/-38 B（Flash/RAM）。Move six equality or fixed-prefix comparison keys to flash using linked strcmp_P/strncmp_P. Preserve text, comparison length, gates, errors and hardware operations. MD settings and lock-on key, SNES…

### 7. 整数の幅・単位 — getCartInfo_NGP のループ変数 i

- 根拠　0から17で終了する32ビットの無符号カウンタ。関数内の定数のみELFで確認。
- 変更案　終端値を保持できる uint8_t に狭める。アドレス・オフセット計算が必要な箇所だけ演算前に元の幅に戻す。
- 容量の見込み　カウンタ表現は4→1 B。既に最適化済みならFlash差0 B。ループの命令を比較。
- 確認事項　最終インクリメント、暗黙の整数昇格、乗算オーバーフロー、参照渡し・外部書換えを確認。
- [`Cart_Reader/NGP.ino:146`](https://github.com/fakkuyuu/cartreaderPC/blob/92833ad999830699d9f8be10e733fa204c138862/Cart_Reader/NGP.ino#L146) `getCartInfo_NGP`　`for (uint32_t i = 0; i < 17; i++) {`
- 類似の過去差分 [`r120-pce-capacity-in-sixteens`](https://github.com/fakkuyuu/cartreaderPC/commit/8da76f604b8c475bde1284d5776074d1e09c7a3c)。Flash実測は単独 -48 B、累積時 -48 B。この候補の予測値には加算しない。
- 過去案 `r120-ngp-numeric-app-id`（adopted）。単独 -60/+0 B、累積時 -60/+0 B（Flash/RAM）。Round119 disassembly at 0x1cce6 and 0x1ccf4 reads 0x20 then 0x21. Keep those reads explicit, preserve the three exceptions and NUL at cartID[4]. Previous work: r112 matched four text digits after snprintf.…
- 過去案 `r117-ngp-license-selected-prefix`（adopted）。単独 -4/+0 B、累積時 -4/+0 B（Flash/RAM）。Select one of the two NGP license prefixes from its first byte and compare the common suffix once; preserve both complete 28-byte accepted signatures. The two leading characters are disjoint; choosing a prefix…

### 8. レジスタ退避 — read_NES の入口と復帰

- 根拠　0x24544で r8, r9, r10, r11, r14, r15, r16, r17, r28, r29 のpushと逆順popを確認。呼出先に createFolderAndOpenFile, startProgressBar, readPRG。
- 変更案　下記の幅広ローカルが呼出しをまたぐか確認し、生存区間を絞る。独立した低頻度分岐にのみ必要な値は、その分岐内で計算する案を比較。
- 容量の見込み　確認した1組の入口・出口は40 B。1ペア消えれば直接4 B、残るペア・新規呼出しのため純減は未定。
- 確認事項　時間依存のGPIO・NOPは動かさず、各return・エラー分岐と共通プロローグへの切替を再計測。
- [`Cart_Reader/NES.ino:935`](https://github.com/fakkuyuu/cartreaderPC/blob/92833ad999830699d9f8be10e733fa204c138862/Cart_Reader/NES.ino#L935) `read_NES`　`void read_NES(const char* fileSuffix, const byte* header, const uint8_t headersize, const boolean renamerom) {`
- [`Cart_Reader/NES.ino:940`](https://github.com/fakkuyuu/cartreaderPC/blob/92833ad999830699d9f8be10e733fa204c138862/Cart_Reader/NES.ino#L940) `read_NES`　`uint32_t processedProgressBar = 0;`
- [`Cart_Reader/NES.ino:941`](https://github.com/fakkuyuu/cartreaderPC/blob/92833ad999830699d9f8be10e733fa204c138862/Cart_Reader/NES.ino#L941) `read_NES`　`uint32_t totalProgressBar = (uint32_t)(headersize + prgsize * 16 * 1024 + chrsize * 4 * 1024);`
- 類似の過去差分 [`r116-ngp-status-suffix`](https://github.com/fakkuyuu/cartreaderPC/commit/c3a066fb55f88a75d1c2ed6e9603aa718bda38c2)。Flash実測は単独 +0 B、累積時 -70 B。この候補の予測値には加算しない。
- 表示した箇所に対応するファイル・関数名の台帳一致は0件。

### 9. 正規化した機械語 — verifyCRC 周辺の 8 命令

- 根拠　verifyCRC@0x2660a, writeMPK@0x26998, n64ControllerMenu@0x26bba, n64ControllerMenu@0x26f60。各16 B、独立4か所。命令 adc adc ldi ldi ldi ldi movw movw。
- 変更案　リンク先の演算を照合し、同じ入力・出力を持つ小関数にまとめる。異なる物理レジスタの割付だけを吸収。
- 容量の見込み　CALL 4 B/箇所・RET 2 Bで仮計算するとFlash 30 B減。引数移動・SREG保存・LTOを含まない。
- 確認事項　生きているレジスタとSREGの利用を各アドレス前後で照合。命令列だけを切り出さない。
- [`Cart_Reader/N64.ino:1663`](https://github.com/fakkuyuu/cartreaderPC/blob/92833ad999830699d9f8be10e733fa204c138862/Cart_Reader/N64.ino#L1663) `verifyCRC`　`void verifyCRC() {`
- [`Cart_Reader/N64.ino:1796`](https://github.com/fakkuyuu/cartreaderPC/blob/92833ad999830699d9f8be10e733fa204c138862/Cart_Reader/N64.ino#L1796) `writeMPK`　`void writeMPK() {`
- [`Cart_Reader/N64.ino:186`](https://github.com/fakkuyuu/cartreaderPC/blob/92833ad999830699d9f8be10e733fa204c138862/Cart_Reader/N64.ino#L186) `n64ControllerMenu`　`void n64ControllerMenu() {`
- 過去案 `r126-n64-mpk-progress-from-address`（rejected）。単独 +22/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Derive progress from existing 512-aligned loop address at four MPK paths, preserving each 0x7FFF total, initial zero, 512..32768 updates, and blink/delay/file/interrupt ordering. Checked all 64 positions. R100…
- 過去案 `r102-n64-mpk-close`（rejected）。単独 +60/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Share identical controller pak progress update and file-close sequence.

### 10. 整数の幅・単位 — processSramReadR58_WS のループ変数 w

- 根拠　0から512で終了する32ビットの無符号カウンタ。関数本体をELFで確認。
- 変更案　終端値を保持できる uint16_t に狭める。アドレス・オフセット計算が必要な箇所だけ演算前に元の幅に戻す。
- 容量の見込み　カウンタ表現は4→2 B。既に最適化済みならFlash差0 B。ループの命令を比較。
- 確認事項　最終インクリメント、暗黙の整数昇格、乗算オーバーフロー、参照渡し・外部書換えを確認。
- [`Cart_Reader/WS.ino:497`](https://github.com/fakkuyuu/cartreaderPC/blob/92833ad999830699d9f8be10e733fa204c138862/Cart_Reader/WS.ino#L497) `processSramReadR58_WS`　`for (uint32_t w = 0; w < 512; w++) {`
- 類似の過去差分 [`r120-pce-capacity-in-sixteens`](https://github.com/fakkuyuu/cartreaderPC/commit/8da76f604b8c475bde1284d5776074d1e09c7a3c)。Flash実測は単独 -48 B、累積時 -48 B。この候補の予測値には加算しない。
- 過去案 `r124-ws-sram-block-index16`（rejected）。単独 +0/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Narrow both 0..511 SRAM loop counters to uint16_t; retain wide base address arithmetic and byte order. R123 narrowed EEPROM chunk length, not SRAM counters.

### 11. レジスタ退避 — getCartInfo_VB の入口と復帰

- 根拠　0x2017aで r10, r11, r12, r13, r14, r15, r28, r29 のpushと逆順popを確認。呼出先に readWord_VB, display_Clear, showRomNameLine。
- 変更案　下記の幅広ローカルが呼出しをまたぐか確認し、生存区間を絞る。独立した低頻度分岐にのみ必要な値は、その分岐内で計算する案を比較。
- 容量の見込み　確認した1組の入口・出口は32 B。1ペア消えれば直接4 B、残るペア・新規呼出しのため純減は未定。
- 確認事項　時間依存のGPIO・NOPは動かさず、各return・エラー分岐と共通プロローグへの切替を再計測。
- [`Cart_Reader/VBOY.ino:290`](https://github.com/fakkuyuu/cartreaderPC/blob/92833ad999830699d9f8be10e733fa204c138862/Cart_Reader/VBOY.ino#L290) `getCartInfo_VB`　`void getCartInfo_VB() {`
- [`Cart_Reader/VBOY.ino:294`](https://github.com/fakkuyuu/cartreaderPC/blob/92833ad999830699d9f8be10e733fa204c138862/Cart_Reader/VBOY.ino#L294) `getCartInfo_VB`　`for (unsigned long address = 0x10000; address <= 0x400000; address *= 2) {`
- 類似の過去差分 [`r116-ngp-status-suffix`](https://github.com/fakkuyuu/cartreaderPC/commit/c3a066fb55f88a75d1c2ed6e9603aa718bda38c2)。Flash実測は単独 +0 B、累積時 -70 B。この候補の予測値には加算しない。
- 過去案 `r119-handheld-wait-prompt`（adopted）。単独 -28/+0 B、累積時 -28/+0 B（Flash/RAM）。Use the linked prompt/update/wait sequence at NGP, WS and Virtual Boy UI sites. The existing operations and order are identical. Prior: Previous menu string and geometry trials did not replace these three…
- 過去案 `r118-vb-direct-serial-capacity`（rejected）。単独 +2/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Spend 11 flash data bytes over the group table to remove the second lookup loop. Serial words stay contiguous, unknowns and the SRAM side effect stay unchanged. Prior work: r109-vb-serial-groups (-2/0) used…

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

- `_Z7readPRGb` 6980 B（`t`）
- `_Z7readCHRb` 4004 B（`t`）
- `_Z7gbxMenuv` 3840 B（`t`）
- `_ZL20handlePcMenuInputR82chRbRh` 3558 B（`t`）
- `_Z7gbaMenuv` 3086 B（`t`）
- `_Z7nesMenuv` 2832 B（`t`）
- `_Z14getCartInfo_MDv` 2670 B（`t`）
- `main` 2574 B（`T`）

完全一致の機械語列は1件。呼出しの仮定を置いた推定上位を示す。

- 推定 2 B、12 B × 2か所。`writeSdBufferBlock()` @ 0x143b4、`readSdBufferBlock()` @ 0x15ab0

照合した台帳は1,183件。候補の完全差分IDが未確定の履歴は1件。投入時に現行台帳で正式な事前照合を行う。
