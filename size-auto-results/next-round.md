# 次回のファーム容量調査

対象は `hw3-flash-off`。実測は Flash **190,736 B**、静的RAM **5,098 B**。[計測Run](https://github.com/fakkuyuu/cartreaderPC/actions/runs/46873421464/attempts/1)
測定した[ソース](https://github.com/fakkuyuu/cartreaderPC/tree/0f272e5d671ee70768ecfac1ec4d7882f9e950e4/Cart_Reader) の `Cart_Reader` ツリーは `281d1f2edb030d359e29c30846eb37cb394d6640`。次回の共通親には作業ブランチの統合確定コミットを確認して使う。

## チャットに渡す依頼

> CartReaderPCの次回を担当してください。開始前に作業ブランチ experiment/size-reduction-phase2 の先端、現在の依頼とActionsを確認し、先約があればそのRunを報告してください。この資料と候補台帳を出発点に、HW3で実行される箇所をレビューし、16案を同じ確定版から各1ブランチ・1ソースコミットで実装してください。旧案との差と機能維持の根拠を記録し、台帳照合後、完全SHAと実測基準を登録してpush・Actions投入まで1回でお願いします。プロファイルは hw3-flash-off、auto_integrate は true、dry_run は false。Flash・静的RAMがともに増えず一方が減れば採用。Flash増が1〜32 BでRAM減がその2倍以上でも採用。エラー・CRC・ファイル名・SD/PC保存・単体操作・2M転送・GPIO順序・NOPを維持し、機種やビルド設定は変えません。累積Flashは3桁削減を目標にし、実測と区別してください。master反映・実機書込は行わず、計測Runのリンクを返してください。

## 直前の計測から

採用 12/16。単独でFlash増 3件、Flash・RAM同値 1件、単独差分を確定できなかった候補 0件。

- 最大の採用差分 `r124-md-ssf2-boundary-arithmetic`。Flashは単独 -114 B、累積時 -114 B。
- `r124-gba-flash-block-bounds` 単独Flash +76 B。
- `r124-gba-sram-read-verify-blocks` 単独Flash +30 B。 新しく出現したコードシンボル `_ZL20readOrVerifySram_GBAmb` 258 B。 縮小側の最大シンボル `_Z7gbaMenuv` -170 B。
- `r124-md-lockon-sonic2-read-traversal` 単独Flash +22 B。 新しく出現したコードシンボル `_ZL19readMdAdditionalRomPjbRmm` 256 B。 縮小側の最大シンボル `_Z10readROM_MDv` -238 B。

リンクの重なりや特殊化があるため、シンボル差は関数別の手掛かりとして読む。[高成績回との比較と再検証](README-next-round.md)。

## 実装を検討する候補

検出42件から12件を表示。数値モデルは命令・データの一部を対象とした仮計算で、採用には独立・累積ビルドの両方が必要。ソース行は各プロファイルの条件分岐を確認する。

### 1. 定数テーブル — crc32Nibble のXOR分解

- 根拠　実表16要素すべてで T[i] = T[i % 4] XOR T[i − i % 4] が一致。
- 変更案　先頭4件と4件おきの4件を別々にPROGMEMに置き、添字の下位・上位で読んでXORする。
- 容量の見込み　Flashの表のみ 64→32 B、32 B減。2回目の読出し・XOR・各展開先のコード代は差し引く。静的RAM直接差0 B。
- 確認事項　元の表の全添字、表の外の補正ビット、最終CRCを比較。ROMダンプ／2M転送では追加読出しの速度も評価。
- [`Cart_Reader/Cart_Reader.ino:521`](https://github.com/fakkuyuu/cartreaderPC/blob/0f272e5d671ee70768ecfac1ec4d7882f9e950e4/Cart_Reader/Cart_Reader.ino#L521) `crc32Nibble`　`crc32Nibble`
- [`Cart_Reader/Cart_Reader.ino:528`](https://github.com/fakkuyuu/cartreaderPC/blob/0f272e5d671ee70768ecfac1ec4d7882f9e950e4/Cart_Reader/Cart_Reader.ino#L528) `crc32Nibble`　`const uint32_t low = pgm_read_dword(crc32Nibble + (index & 15));`
- [`Cart_Reader/Cart_Reader.ino:529`](https://github.com/fakkuyuu/cartreaderPC/blob/0f272e5d671ee70768ecfac1ec4d7882f9e950e4/Cart_Reader/Cart_Reader.ino#L529) `crc32Nibble`　`return (low >> 4) ^ pgm_read_dword(crc32Nibble + ((uint8_t(low) ^ ((index & 0x7F) >> 4)) & 15));`
- 類似の過去差分 [`r119-md-packed-size-fix-groups`](https://github.com/fakkuyuu/cartreaderPC/commit/ac6dea325f401a2ae1255af9801ec91a5ce4e41a)。Flash実測は単独 -14 B、累積時 -14 B。この候補の予測値には加算しない。
- 表示した箇所に対応するファイル・関数名の台帳一致は0件。

### 2. 正規化した機械語 — n64Menu 周辺の 8 命令

- 根拠　n64Menu@0x222a8, n64Menu@0x225e8, readROM_MD@0x23538, readROM_MD@0x23764。各16 B、独立6か所。命令 lsr ror ror ror cp cpc cpc cpc。
- 変更案　リンク先の演算を照合し、同じ入力・出力を持つ小関数にまとめる。異なる物理レジスタの割付だけを吸収。
- 容量の見込み　CALL 4 B/箇所・RET 2 Bで仮計算するとFlash 54 B減。引数移動・SREG保存・LTOを含まない。
- 確認事項　生きているレジスタとSREGの利用を各アドレス前後で照合。命令列だけを切り出さない。
- [`Cart_Reader/N64.ino:125`](https://github.com/fakkuyuu/cartreaderPC/blob/0f272e5d671ee70768ecfac1ec4d7882f9e950e4/Cart_Reader/N64.ino#L125) `n64Menu`　`void n64Menu() {`
- [`Cart_Reader/MD.ino:1480`](https://github.com/fakkuyuu/cartreaderPC/blob/0f272e5d671ee70768ecfac1ec4d7882f9e950e4/Cart_Reader/MD.ino#L1480) `readROM_MD`　`void readROM_MD() {`
- [`Cart_Reader/VBOY.ino:92`](https://github.com/fakkuyuu/cartreaderPC/blob/0f272e5d671ee70768ecfac1ec4d7882f9e950e4/Cart_Reader/VBOY.ino#L92) `vboyMenu`　`void vboyMenu() {`
- 過去案 `r124-md-ssf2-boundary-arithmetic`（adopted）。単独 -114/+0 B、累積時 -114/+0 B（Flash/RAM）。Replace eleven exact boundary branches with aligned range arithmetic. 15,361 block positions checked; pair-register arguments and offsets match. Keep write-before-offset order. R60 shared pair writes only.
- 過去案 `r124-md-lockon-sonic2-read-traversal`（rejected）。単独 +22/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Share outer lock-on and Sonic2 traversal; preserve each base formula, size reevaluation, first lock-on header skip, SVP clock flag, checksum destination, LED and progress. R83 shared inner bus read only.

### 3. 既存関数の再利用 — 既にリンク済みの showPathEllipsisAndUpdate

- 根拠　関数全体の3呼出しが引数対応・順序を含め1か所で一致。先頭リンクが既存定義。
- 変更案　一致箇所を showPathEllipsisAndUpdate() 相当の1呼出しに置換。既存定義を再利用する。
- 容量の見込み　各操作が独立CALLなら、呼出命令部分の粗い差は4〜8 B減。インライン・引数準備・末尾呼出しは別途確認。
- 確認事項　引数評価を早めても値が変わらないこと、型・副作用・エラー表示・I/O順を照合。
- [`Cart_Reader/Cart_Reader.ino:3364`](https://github.com/fakkuyuu/cartreaderPC/blob/0f272e5d671ee70768ecfac1ec4d7882f9e950e4/Cart_Reader/Cart_Reader.ino#L3364) `showPathEllipsisAndUpdate`　`void __attribute__((noinline)) showPathEllipsisAndUpdate() {`
- [`Cart_Reader/WS.ino:581`](https://github.com/fakkuyuu/cartreaderPC/blob/0f272e5d671ee70768ecfac1ec4d7882f9e950e4/Cart_Reader/WS.ino#L581) `showFileProgressP18_WS`　`print_Msg(filePath);`
- 類似の過去差分 [`r120-save-verify-error-count`](https://github.com/fakkuyuu/cartreaderPC/commit/380a46b3fe5bebdf76710a97b1d6885b4843f063)。Flash実測は単独 -84 B、累積時 -84 B。この候補の予測値には加算しない。
- 過去案 `r123-ws-existing-path-progress`（rejected）。単独 +0/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Delete duplicate WS helper and call existing linked showPathEllipsisAndUpdate twice; same path, ellipsis, update. Unlike rejected R121 WS println/update, no new helper or arguments.
- 過去案 `r121-ws-println-display-update`（rejected）。単独 +4/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Share four WS flash-string println/display_Update pairs. Include a forward declaration for the setup_WS call; preserve message text, operation order, write/erase sequencing and surrounding file-close behavior.

### 4. 整数の幅・単位 — getCartInfo_NGP のループ変数 addr

- 根拠　0から28で終了する32ビットの無符号カウンタ。関数内の定数のみELFで確認。
- 変更案　終端値を保持できる uint8_t に狭める。アドレス・オフセット計算が必要な箇所だけ演算前に元の幅に戻す。
- 容量の見込み　カウンタ表現は4→1 B。既に最適化済みならFlash差0 B。ループの命令を比較。
- 確認事項　最終インクリメント、暗黙の整数昇格、乗算オーバーフロー、参照渡し・外部書換えを確認。
- [`Cart_Reader/NGP.ino:124`](https://github.com/fakkuyuu/cartreaderPC/blob/0f272e5d671ee70768ecfac1ec4d7882f9e950e4/Cart_Reader/NGP.ino#L124) `getCartInfo_NGP`　`for (uint32_t addr = 0; addr < 28; addr++)`
- 類似の過去差分 [`r120-pce-capacity-in-sixteens`](https://github.com/fakkuyuu/cartreaderPC/commit/8da76f604b8c475bde1284d5776074d1e09c7a3c)。Flash実測は単独 -48 B、累積時 -48 B。この候補の予測値には加算しない。
- 過去案 `r120-ngp-numeric-app-id`（adopted）。単独 -60/+0 B、累積時 -60/+0 B（Flash/RAM）。Round119 disassembly at 0x1cce6 and 0x1ccf4 reads 0x20 then 0x21. Keep those reads explicit, preserve the three exceptions and NUL at cartID[4]. Previous work: r112 matched four text digits after snprintf.…
- 過去案 `r117-ngp-license-selected-prefix`（adopted）。単独 -4/+0 B、累積時 -4/+0 B（Flash/RAM）。Select one of the two NGP license prefixes from its first byte and compare the common suffix once; preserve both complete 28-byte accepted signatures. The two leading characters are disjoint; choosing a prefix…

### 5. レジスタ退避 — readROM_MD の入口と復帰

- 根拠　0x2322cで r2, r3, r4, r5, r6, r7, r8, r9, r10, r11, r12, r13, r14, r15, r16, r28, r29 のpushと逆順popを確認。呼出先に dataIn_MD, createFolderAndOpenFile, enableSram_MD。
- 変更案　下記の幅広ローカルが呼出しをまたぐか確認し、生存区間を絞る。独立した低頻度分岐にのみ必要な値は、その分岐内で計算する案を比較。
- 容量の見込み　確認した1組の入口・出口は68 B。1ペア消えれば直接4 B、残るペア・新規呼出しのため純減は未定。
- 確認事項　時間依存のGPIO・NOPは動かさず、各return・エラー分岐と共通プロローグへの切替を再計測。
- [`Cart_Reader/MD.ino:1480`](https://github.com/fakkuyuu/cartreaderPC/blob/0f272e5d671ee70768ecfac1ec4d7882f9e950e4/Cart_Reader/MD.ino#L1480) `readROM_MD`　`void readROM_MD() {`
- [`Cart_Reader/MD.ino:1504`](https://github.com/fakkuyuu/cartreaderPC/blob/0f272e5d671ee70768ecfac1ec4d7882f9e950e4/Cart_Reader/MD.ino#L1504) `readROM_MD`　`uint32_t processedProgressBar = 0;`
- [`Cart_Reader/MD.ino:1505`](https://github.com/fakkuyuu/cartreaderPC/blob/0f272e5d671ee70768ecfac1ec4d7882f9e950e4/Cart_Reader/MD.ino#L1505) `readROM_MD`　`uint32_t totalProgressBar = (uint32_t)(cartSize);`
- 類似の過去差分 [`r116-ngp-status-suffix`](https://github.com/fakkuyuu/cartreaderPC/commit/c3a066fb55f88a75d1c2ed6e9603aa718bda38c2)。Flash実測は単独 +0 B、累積時 -70 B。この候補の予測値には加算しない。
- 過去案 `r124-md-ssf2-boundary-arithmetic`（adopted）。単独 -114/+0 B、累積時 -114/+0 B（Flash/RAM）。Replace eleven exact boundary branches with aligned range arithmetic. 15,361 block positions checked; pair-register arguments and offsets match. Keep write-before-offset order. R60 shared pair writes only.
- 過去案 `r124-md-lockon-sonic2-read-traversal`（rejected）。単独 +22/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Share outer lock-on and Sonic2 traversal; preserve each base formula, size reevaluation, first lock-on header skip, SVP clock flag, checksum destination, LED and progress. R83 shared inner bus read only.

### 6. 定数テーブル — nesRomSizes の指数表現

- 根拠　14個すべてが0または2の冪。ELFの各要素は2 B。
- 変更案　ゼロ用の符号を別に設け、他は指数1バイトで格納。読み出し時に元の unsigned 型で復元。
- 容量の見込み　表のみ 28→14 B。指数展開命令を含む正味B数は未計測。
- 確認事項　ゼロ、最大シフト、整数昇格、元の順序・単位を全要素比較。
- [`Cart_Reader/NES.ino:388`](https://github.com/fakkuyuu/cartreaderPC/blob/0f272e5d671ee70768ecfac1ec4d7882f9e950e4/Cart_Reader/NES.ino#L388) `nesRomSizes`　`nesRomSizes`
- [`Cart_Reader/NES.ino:389`](https://github.com/fakkuyuu/cartreaderPC/blob/0f272e5d671ee70768ecfac1ec4d7882f9e950e4/Cart_Reader/NES.ino#L389) `nesRomSizes`　`static const uint16_t* const PRG = nesRomSizes + 2;`
- [`Cart_Reader/NES.ino:393`](https://github.com/fakkuyuu/cartreaderPC/blob/0f272e5d671ee70768ecfac1ec4d7882f9e950e4/Cart_Reader/NES.ino#L393) `nesRomSizes`　`static const uint16_t* const CHR = nesRomSizes;`
- 類似の過去差分 [`r119-md-packed-size-fix-groups`](https://github.com/fakkuyuu/cartreaderPC/commit/ac6dea325f401a2ae1255af9801ec91a5ce4e41a)。Flash実測は単独 -14 B、累積時 -14 B。この候補の予測値には加算しない。
- 表示した箇所に対応するファイル・関数名の台帳一致は0件。

### 7. 正規化した機械語 — showSizeP21_SMS 周辺の 8 命令

- 根拠　showSizeP21_SMS@0xc698, readAndShowFlashFileSize_N64@0x1029a, getCartInfo_MD@0x1c12c, getCartInfo_MD@0x1c538。各16 B、独立6か所。命令 mov mov mov ldi lsr ror ror lsr。
- 変更案　リンク先の演算を照合し、同じ入力・出力を持つ小関数にまとめる。異なる物理レジスタの割付だけを吸収。
- 容量の見込み　CALL 4 B/箇所・RET 2 Bで仮計算するとFlash 54 B減。引数移動・SREG保存・LTOを含まない。
- 確認事項　生きているレジスタとSREGの利用を各アドレス前後で照合。命令列だけを切り出さない。
- [`Cart_Reader/SMS.ino:321`](https://github.com/fakkuyuu/cartreaderPC/blob/0f272e5d671ee70768ecfac1ec4d7882f9e950e4/Cart_Reader/SMS.ino#L321) `showSizeP21_SMS`　`static void showSizeP21_SMS() {`
- [`Cart_Reader/N64.ino:3901`](https://github.com/fakkuyuu/cartreaderPC/blob/0f272e5d671ee70768ecfac1ec4d7882f9e950e4/Cart_Reader/N64.ino#L3901) `readAndShowFlashFileSize_N64`　`static void readAndShowFlashFileSize_N64() {`
- [`Cart_Reader/MD.ino:959`](https://github.com/fakkuyuu/cartreaderPC/blob/0f272e5d671ee70768ecfac1ec4d7882f9e950e4/Cart_Reader/MD.ino#L959) `getCartInfo_MD`　`void getCartInfo_MD() {`
- [`Cart_Reader/VBOY.ino:290`](https://github.com/fakkuyuu/cartreaderPC/blob/0f272e5d671ee70768ecfac1ec4d7882f9e950e4/Cart_Reader/VBOY.ino#L290) `getCartInfo_VB`　`void getCartInfo_VB() {`
- 過去案 `r120-md-lockon-entry-and-sonic2`（rejected）。単独 +6/-14 B、累積時 +8/-14 B（Flash/RAM）。The base ID is exactly 14 bytes with a guaranteed NUL at 14. Test its checksum first and preserve the 13-byte Sonic 2 prefix, revision bounds and bank command. Previous work: r117 moved Sonic 1/3 keys, r118…
- 過去案 `r120-md-shared-checksum-and-plus`（adopted）。単独 -18/+0 B、累積時 -18/+0 B（Flash/RAM）。Use the existing padded 16-bit renderer and one flash separator for four sites. Preserve all mode guards, capitalized hex digits, three independent totals and output order. Previous work: md-checksum-display…

### 8. 整数の幅・単位 — getCartInfo_NGP のループ変数 i

- 根拠　0から17で終了する32ビットの無符号カウンタ。関数内の定数のみELFで確認。
- 変更案　終端値を保持できる uint8_t に狭める。アドレス・オフセット計算が必要な箇所だけ演算前に元の幅に戻す。
- 容量の見込み　カウンタ表現は4→1 B。既に最適化済みならFlash差0 B。ループの命令を比較。
- 確認事項　最終インクリメント、暗黙の整数昇格、乗算オーバーフロー、参照渡し・外部書換えを確認。
- [`Cart_Reader/NGP.ino:146`](https://github.com/fakkuyuu/cartreaderPC/blob/0f272e5d671ee70768ecfac1ec4d7882f9e950e4/Cart_Reader/NGP.ino#L146) `getCartInfo_NGP`　`for (uint32_t i = 0; i < 17; i++) {`
- 類似の過去差分 [`r120-pce-capacity-in-sixteens`](https://github.com/fakkuyuu/cartreaderPC/commit/8da76f604b8c475bde1284d5776074d1e09c7a3c)。Flash実測は単独 -48 B、累積時 -48 B。この候補の予測値には加算しない。
- 過去案 `r120-ngp-numeric-app-id`（adopted）。単独 -60/+0 B、累積時 -60/+0 B（Flash/RAM）。Round119 disassembly at 0x1cce6 and 0x1ccf4 reads 0x20 then 0x21. Keep those reads explicit, preserve the three exceptions and NUL at cartID[4]. Previous work: r112 matched four text digits after snprintf.…
- 過去案 `r117-ngp-license-selected-prefix`（adopted）。単独 -4/+0 B、累積時 -4/+0 B（Flash/RAM）。Select one of the two NGP license prefixes from its first byte and compare the common suffix once; preserve both complete 28-byte accepted signatures. The two leading characters are disjoint; choosing a prefix…

### 9. レジスタ退避 — gbMenu の入口と復帰

- 根拠　0x2287eで r4, r5, r6, r7, r10, r11, r12, r13, r14, r15, r16, r17, r28, r29 のpushと逆順popを確認。呼出先に chooseFlashMenuOption, resetArduino, display_Clear。
- 変更案　下記の幅広ローカルが呼出しをまたぐか確認し、生存区間を絞る。独立した低頻度分岐にのみ必要な値は、その分岐内で計算する案を比較。
- 容量の見込み　確認した1組の入口・出口は56 B。1ペア消えれば直接4 B、残るペア・新規呼出しのため純減は未定。
- 確認事項　時間依存のGPIO・NOPは動かさず、各return・エラー分岐と共通プロローグへの切替を再計測。
- [`Cart_Reader/GB.ino:498`](https://github.com/fakkuyuu/cartreaderPC/blob/0f272e5d671ee70768ecfac1ec4d7882f9e950e4/Cart_Reader/GB.ino#L498) `gbMenu`　`void gbMenu() {`
- [`Cart_Reader/GB.ino:537`](https://github.com/fakkuyuu/cartreaderPC/blob/0f272e5d671ee70768ecfac1ec4d7882f9e950e4/Cart_Reader/GB.ino#L537) `gbMenu`　`unsigned long wrErrors = verifySRAM_GB();`
- 類似の過去差分 [`r116-ngp-status-suffix`](https://github.com/fakkuyuu/cartreaderPC/commit/c3a066fb55f88a75d1c2ed6e9603aa718bda38c2)。Flash実測は単独 +0 B、累積時 -70 B。この候補の予測値には加算しない。
- 表示した箇所に対応するファイル・関数名の台帳一致は0件。

### 10. 正規化した機械語 — verifyCRC 周辺の 8 命令

- 根拠　verifyCRC@0x26c96, writeMPK@0x27024, n64ControllerMenu@0x27246, n64ControllerMenu@0x275ec。各16 B、独立4か所。命令 adc adc ldi ldi ldi ldi movw movw。
- 変更案　リンク先の演算を照合し、同じ入力・出力を持つ小関数にまとめる。異なる物理レジスタの割付だけを吸収。
- 容量の見込み　CALL 4 B/箇所・RET 2 Bで仮計算するとFlash 30 B減。引数移動・SREG保存・LTOを含まない。
- 確認事項　生きているレジスタとSREGの利用を各アドレス前後で照合。命令列だけを切り出さない。
- [`Cart_Reader/N64.ino:1668`](https://github.com/fakkuyuu/cartreaderPC/blob/0f272e5d671ee70768ecfac1ec4d7882f9e950e4/Cart_Reader/N64.ino#L1668) `verifyCRC`　`void verifyCRC() {`
- [`Cart_Reader/N64.ino:1805`](https://github.com/fakkuyuu/cartreaderPC/blob/0f272e5d671ee70768ecfac1ec4d7882f9e950e4/Cart_Reader/N64.ino#L1805) `writeMPK`　`void writeMPK() {`
- [`Cart_Reader/N64.ino:186`](https://github.com/fakkuyuu/cartreaderPC/blob/0f272e5d671ee70768ecfac1ec4d7882f9e950e4/Cart_Reader/N64.ino#L186) `n64ControllerMenu`　`void n64ControllerMenu() {`
- 過去案 `r102-n64-mpk-close`（rejected）。単独 +60/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Share identical controller pak progress update and file-close sequence.
- 過去案 `r100-n64-mpk-progress`（independent_rejected）。単独 +18/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Share Controller Pak progress updates with the same local counter and 0x7FFF limit.

### 11. 整数の幅・単位 — processSramReadR58_WS のループ変数 w

- 根拠　0から512で終了する32ビットの無符号カウンタ。関数本体をELFで確認。
- 変更案　終端値を保持できる uint16_t に狭める。アドレス・オフセット計算が必要な箇所だけ演算前に元の幅に戻す。
- 容量の見込み　カウンタ表現は4→2 B。既に最適化済みならFlash差0 B。ループの命令を比較。
- 確認事項　最終インクリメント、暗黙の整数昇格、乗算オーバーフロー、参照渡し・外部書換えを確認。
- [`Cart_Reader/WS.ino:497`](https://github.com/fakkuyuu/cartreaderPC/blob/0f272e5d671ee70768ecfac1ec4d7882f9e950e4/Cart_Reader/WS.ino#L497) `processSramReadR58_WS`　`for (uint32_t w = 0; w < 512; w++) {`
- 類似の過去差分 [`r120-pce-capacity-in-sixteens`](https://github.com/fakkuyuu/cartreaderPC/commit/8da76f604b8c475bde1284d5776074d1e09c7a3c)。Flash実測は単独 -48 B、累積時 -48 B。この候補の予測値には加算しない。
- 過去案 `r124-ws-sram-block-index16`（rejected）。単独 +0/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Narrow both 0..511 SRAM loop counters to uint16_t; retain wide base address arithmetic and byte order. R123 narrowed EEPROM chunk length, not SRAM counters.

### 12. レジスタ退避 — readRomBanks_SNES の入口と復帰

- 根拠　0x2a6ecで r8, r9, r10, r11, r14, r15, r16, r17, r28, r29 のpushと逆順popを確認。呼出先に startProgressBar, blinkLED。
- 変更案　下記の幅広ローカルが呼出しをまたぐか確認し、生存区間を絞る。独立した低頻度分岐にのみ必要な値は、その分岐内で計算する案を比較。
- 容量の見込み　確認した1組の入口・出口は40 B。1ペア消えれば直接4 B、残るペア・新規呼出しのため純減は未定。
- 確認事項　時間依存のGPIO・NOPは動かさず、各return・エラー分岐と共通プロローグへの切替を再計測。
- [`Cart_Reader/SNES.ino:710`](https://github.com/fakkuyuu/cartreaderPC/blob/0f272e5d671ee70768ecfac1ec4d7882f9e950e4/Cart_Reader/SNES.ino#L710) `readRomBanks_SNES`　`static void readRomBanks_SNES(unsigned int start, unsigned int total, FsFile* file, uint16_t initialAddress) {`
- [`Cart_Reader/SNES.ino:715`](https://github.com/fakkuyuu/cartreaderPC/blob/0f272e5d671ee70768ecfac1ec4d7882f9e950e4/Cart_Reader/SNES.ino#L715) `readRomBanks_SNES`　`uint32_t processedProgressBar = 0;`
- [`Cart_Reader/SNES.ino:716`](https://github.com/fakkuyuu/cartreaderPC/blob/0f272e5d671ee70768ecfac1ec4d7882f9e950e4/Cart_Reader/SNES.ino#L716) `readRomBanks_SNES`　`uint32_t totalProgressBar = (uint32_t)(total - start) * 1024;`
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
- `_Z7gbaMenuv` 3090 B（`t`）
- `_Z7nesMenuv` 2832 B（`t`）
- `_Z14getCartInfo_MDv` 2792 B（`t`）
- `main` 2602 B（`T`）

完全一致の機械語列は1件。呼出しの仮定を置いた推定上位を示す。

- 推定 2 B、12 B × 2か所。`writeSdBufferBlock()` @ 0x145de、`readSdBufferBlock()` @ 0x15d26

照合した台帳は1,119件。候補の完全差分IDが未確定の履歴は1件。投入時に現行台帳で正式な事前照合を行う。
