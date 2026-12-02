# 次回のファーム容量調査

対象は `hw3-flash-off`。実測は Flash **192,946 B**、静的RAM **5,098 B**。[計測Run](https://github.com/fakkuyuu/cartreaderPC/actions/runs/46780341335/attempts/1)
測定した[ソース](https://github.com/fakkuyuu/cartreaderPC/tree/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader) の `Cart_Reader` ツリーは `c764a4f3223ec17ba96e10682bdaf94df9348b44`。次回の共通親には作業ブランチの統合確定コミットを確認して使う。

## チャットに渡す依頼

> CartReaderPCの次回を担当してください。開始前に作業ブランチ experiment/size-reduction-phase2 の先端、現在の依頼とActionsを確認し、先約があればそのRunを報告してください。この資料と候補台帳を出発点に、HW3で実行される箇所をレビューし、16案を同じ確定版から各1ブランチ・1ソースコミットで実装してください。旧案との差と機能維持の根拠を記録し、台帳照合後、完全SHAと実測基準を登録してpush・Actions投入まで1回でお願いします。プロファイルは hw3-flash-off、auto_integrate は true、dry_run は false。Flash・静的RAMがともに増えず一方が減れば採用。Flash増が1〜32 BでRAM減がその2倍以上でも採用。エラー・CRC・ファイル名・SD/PC保存・単体操作・2M転送・GPIO順序・NOPを維持し、機種やビルド設定は変えません。累積Flashは3桁削減を目標にし、実測と区別してください。master反映・実機書込は行わず、計測Runのリンクを返してください。

## ソースで比較する箇所

リンク先で引数・分岐・エラー処理・I/O順を比較する。関数がELFに現れていても個々の行はビルド条件を確認する。以下の回数はソース上の回数。削減バイト数は実装後の計測で決まる。

### 1. 同じ関数で引数を変えて `write_prg_byte → dumpPRG16KiB` を反復

- [`Cart_Reader/NES.ino:2430`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/NES.ino#L2430) `readPRG`（7142 B） `write_prg_byte(0x8008, i); dumpPRG16KiB(base);`
- [`Cart_Reader/NES.ino:3030`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/NES.ino#L3030) `readPRG`（7142 B） `write_prg_byte(0x8000 | (i << 2), 0); dumpPRG16KiB(base);`
- [`Cart_Reader/NES.ino:3210`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/NES.ino#L3210) `readPRG`（7142 B） `write_prg_byte(0xF000 + ((i & 0x0E) << 6) + ((i & 0x01) << 5), i); dumpPRG16KiB(base);`
- 過去案 `r121-nes-prg-write-dump16`（adopted）。単独 -6/+0 B、累積時 -6/+0 B（Flash/RAM）。Factor the repeated register write followed by 16 KiB PRG bank dump at MMC5, Mapper 210 and Mapper 290. Preserve each address/value expression, preceding register writes, loop bounds and write-before-read…
- 過去案 `r101-nes-mapper19-init-loop`（independent_rejected）。単独 +42/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Parameterize the 64-write Mapper 19 RAM init loop for ROM/PRG-RAM reads and SRAM writes, preserving both addresses, values, extra write-enable strobe and subsequent transfer.

### 2. 64関数で `println_Msg → display_Update` が連続

- [`Cart_Reader/Cart_Reader.ino:609`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/Cart_Reader.ino#L609) `printCRC`（関数内シンボルあり、関数単体サイズ不明） `println_Msg(tempCRC); display_Update();`
- [`Cart_Reader/N64.ino:245`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/N64.ino#L245) `showSaveReadP27_N64`（8 B） `println_Msg(label); display_Update();`
- [`Cart_Reader/WS.ino:786`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/WS.ino#L786) `writeWitchOS_WS`（関数内シンボルあり、関数単体サイズ不明） `println_Msg(F("Erasing OS...")); display_Update();`
- 過去案 `r121-ws-println-display-update`（rejected）。単独 +4/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Share four WS flash-string println/display_Update pairs. Include a forward declaration for the setup_WS call; preserve message text, operation order, write/erase sequencing and surrounding file-close behavior.

### 3. 同じ関数で引数を変えて `PcConsole.print → PcConsole.println` を反復

- [`Cart_Reader/NES.ino:1831`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/NES.ino#L1831) `setRAMSize`（関数内シンボルあり、関数単体サイズ不明） `PcConsole.print(pgm_read_byte(&(RAM[i])) / 4); PcConsole.println(FS(SharedFlashText::unitK));`
- [`Cart_Reader/NES.ino:1866`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/NES.ino#L1866) `setRAMSize`（関数内シンボルあり、関数単体サイズ不明） `PcConsole.print(sizeEEP); PcConsole.println(FS(SharedFlashText::unitB));`
- [`Cart_Reader/NES.ino:1890`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/NES.ino#L1890) `setRAMSize`（関数内シンボルあり、関数単体サイズ不明） `PcConsole.print(pgm_read_byte(&(RAM[newramsize]))); PcConsole.println(FS(SharedFlashText::unitK));`
- 過去案 `r121-nes-pc-ram-number-unit`（rejected）。単独 +0/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Share PC-side numeric RAM/EEPROM size plus flash-unit pairs. Preserve each mapper-specific numeric expression/type, unit text and print-then-println sequence.
- 過去案 `r109-nes-pc-ram-unit`（adopted）。単独 -4/+0 B、累積時 -4/+0 B（Flash/RAM）。Reuse the existing space-prefixed KB unit in the PC save-size menu.

### 4. 27関数で `display_Clear → println_Msg` が連続

- [`Cart_Reader/Cart_Reader.ino:1388`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/Cart_Reader.ino#L1388) `starting_letter`（310 B） `display_Clear(); println_Msg(F("[#] [A] [B] [C] [D] [E] [F]"));`
- [`Cart_Reader/MSX.ino:464`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/MSX.ino#L464) `readROM_MSX`（1268 B） `display_Clear(); println_Msg(FS(SharedFlashText::textROMSIZE0K));`
- [`Cart_Reader/WS.ino:337`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/WS.ino#L337) `showCartInfo_WS`（関数内シンボルあり、関数単体サイズ不明） `display_Clear(); println_Msg(FS(SharedFlashText::textCartInfo));`
- 過去案 `r121-msx-clear-print-update`（rejected）。単独 +4/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Share the zero-ROM-size display sequence in readROM_MSX. Preserve display clear, the exact flash-resident message and display update order.
- 過去案 `r121-ws-label-value-lines`（rejected）。単独 +24/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Share repeated WS flash-label plus RAM-text output pairs for game name and checksum. Preserve all label bytes, value buffers, line endings and remaining size/version/prompt output.

### 5. 同じ関数で引数を変えて `print_Msg → println_Msg` を反復

- [`Cart_Reader/SFM.ino:691`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/SFM.ino#L691) `getCartInfo_SFM`（関数内シンボルあり、関数単体サイズ不明） `print_Msg(FS(FSTRING_NAME)); println_Msg(romName);`
- [`Cart_Reader/SFM.ino:702`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/SFM.ino#L702) `getCartInfo_SFM`（関数内シンボルあり、関数単体サイズ不明） `print_Msg(romSize); println_Msg(F("Mbit "));`
- [`Cart_Reader/SFM.ino:717`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/SFM.ino#L717) `getCartInfo_SFM`（関数内シンボルあり、関数単体サイズ不明） `print_Msg(sramSize); println_Msg(F("Kbit"));`
- 過去案 `r121-sfm-label-value-lines`（rejected）。単独 +26/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Share SFM label/value lines for name, version and checksum, plus numeric ROM/SRAM size-unit pairs. Preserve original value types, message bytes, capitalization and print/println order.
- 過去案 `r119-snes-sfm-corrupt-header-display`（adopted）。単独 -26/+0 B、累積時 -26/+0 B（Flash/RAM）。Share the identical three-line corrupt-header display and screen clear; retain caller-specific prompts and error resets. Prior: Earlier header trials focused on checksum or text parsing, not the error display.

### 6. 16関数で `println_Msg → print_Msg` が連続

- [`Cart_Reader/Cart_Reader.ino:2027`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/Cart_Reader.ino#L2027) `aboutScreen`（180 B） `println_Msg(F("github.com/sanni")); print_Msg(F("2025 FW "));`
- [`Cart_Reader/NES.ino:1947`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/NES.ino#L1947) `printNESSettings`（198 B） `println_Msg(mapper); print_Msg(F("PRG SIZE: "));`
- [`Cart_Reader/WS.ino:339`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/WS.ino#L339) `showCartInfo_WS`（関数内シンボルあり、関数単体サイズ不明） `println_Msg(FS(SharedFlashText::textCartInfo)); print_Msg(FS(SharedFlashText::textGame));`
- 過去案 `r121-about-screen-line-transition`（rejected）。単独 +2/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Factor the adjacent about-screen lines into a noinline helper. Keep the newline after github.com/sanni and the same-line 2025 FW prefix before the version.
- 過去案 `r121-ws-label-value-lines`（rejected）。単独 +24/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Share repeated WS flash-label plus RAM-text output pairs for game name and checksum. Preserve all label bytes, value buffers, line endings and remaining size/version/prompt output.

### 7. 同じ関数で引数を変えて `println_Msg → display_Update` を反復

- [`Cart_Reader/SV.ino:389`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/SV.ino#L389) `writeROM_SV`（関数内シンボルあり、関数単体サイズ不明） `println_Msg(F("File must be 1MB")); display_Update();`
- [`Cart_Reader/SV.ino:418`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/SV.ino#L418) `writeROM_SV`（関数内シンボルあり、関数単体サイズ不明） `println_Msg(FS(SharedFlashText::textEraseFailed)); display_Update();`
- [`Cart_Reader/SV.ino:461`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/SV.ino#L461) `writeROM_SV`（関数内シンボルあり、関数単体サイズ不明） `println_Msg(F("Verify failed")); display_Update();`
- 過去案 `r121-sv-error-message-cleanup`（rejected）。単独 +48/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Share the BS memory-pack blank-check and verify-failure cleanup. Retain distinct error messages, blank line, display update, file close, wait and caller return in the same order.
- 過去案 `r115-sv-write-pack-signature`（rejected）。単独 +10/-4 B、累積時 未計測/未計測 B（Flash/RAM）。Keep the BS-X checksum format and expected ID in flash. Preserve the read expressions, uppercase checksum text and error handling.

### 8. 9関数で `println_Msg → updateDisplayAndWait` が連続

- [`Cart_Reader/GB.ino:1006`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/GB.ino#L1006) `getCartInfo_GB`（関数内シンボルあり、関数単体サイズ不明） `println_Msg(F("cart and try again")); updateDisplayAndWait();`
- [`Cart_Reader/SNES.ino:818`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/SNES.ino#L818) `getCartInfo_SNES`（関数内シンボルあり、関数単体サイズ不明） `println_Msg(F("or powercycle if SA1")); updateDisplayAndWait();`
- [`Cart_Reader/SV.ino:473`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/SV.ino#L473) `writeROM_SV`（関数内シンボルあり、関数単体サイズ不明） `println_Msg(F("Finished successfully")); updateDisplayAndWait();`
- 過去案 `r121-gb-error-message-wait`（rejected）。単独 +6/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Factor the final GB header-retry message and update/wait operation. Retain the preceding error and recovery text, retry behavior, screen update and original return flow.
- 過去案 `r121-snes-error-message-wait`（rejected）。単独 +6/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Factor the final SA-1 recovery prompt and display/wait sequence. Keep manual-configuration prompt, errorLvl restoration, recovery text and wait order unchanged.

### 9. 同じ関数で引数を変えて `write_prg_byte → dumpCHR8KiB` を反復

- [`Cart_Reader/NES.ino:3721`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/NES.ino#L3721) `readCHR`（4004 B） `write_prg_byte(0x9000, (i & 0x3F)); dumpCHR8KiB();`
- [`Cart_Reader/NES.ino:4008`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/NES.ino#L4008) `readCHR`（4004 B） `write_prg_byte(0xFF00 + (i << 1), 0); dumpCHR8KiB();`
- [`Cart_Reader/NES.ino:4075`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/NES.ino#L4075) `readCHR`（4004 B） `write_prg_byte(0x8000 + ((i & 0x3C) >> 2), i & 0x03); dumpCHR8KiB();`
- 過去案 `r121-nes-chr-write-dump8`（adopted）。単独 -4/+0 B、累積時 -4/+0 B（Flash/RAM）。Factor the repeated CHR register write followed by an 8 KiB bank dump at MMC5, Mapper 113 and Mapper 290. Preserve the exact expressions, bank-loop bounds and write-before-read sequence.
- 過去案 `r90-nes-bus-conflict-scan-helper`（rejected）。単独 +32/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Extract the identical 0x8000-byte PRG bus-conflict search/read-write loop shared by readPRG mapper 2/30 and readCHR mapper 3/29/66/70/148/152 into one noinline helper parameterized by base address and bank…

### 10. 7関数で `dataOut → controlOut_SNES` が連続

- [`Cart_Reader/SNES.ino:1427`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/SNES.ino#L1427) `writeSnesRegister_SNES`（44 B） `dataOut(); controlOut_SNES();`
- [`Cart_Reader/SNES.ino:2024`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/SNES.ino#L2024) `eraseSRAM`（196 B） `dataOut(); controlOut_SNES();`
- [`Cart_Reader/SV.ino:588`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/SV.ino#L588) `writeCheck_SV`（68 B） `dataOut(); controlOut_SNES();`
- 過去案 `r121-snes-bus-output-pair`（rejected）。単独 +0/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Share the two adjacent SNES dataOut/controlOut_SNES sequences. Retain dataOut before controlOut_SNES and do not move or alter any NOP, delay, clock or register operation.
- 過去案 `r100-snes-clock-disable`（independent_improvement）。単独 -10/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Share conditional CPU clock shutdown in SRAM write and erase paths.

### 11. 同じ関数で引数を変えて `print_Msg → println_Msg` を反復

- [`Cart_Reader/WS.ino:341`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/WS.ino#L341) `showCartInfo_WS`（関数内シンボルあり、関数単体サイズ不明） `print_Msg(FS(SharedFlashText::textGame)); println_Msg(romName);`
- [`Cart_Reader/WS.ino:358`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/WS.ino#L358) `showCartInfo_WS`（関数内シンボルあり、関数単体サイズ不明） `print_Msg(sramSize); println_Msg(F(" Kb"));`
- [`Cart_Reader/WS.ino:367`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/WS.ino#L367) `showCartInfo_WS`（関数内シンボルあり、関数単体サイズ不明） `print_Msg(FS(FSTRING_CHECKSUM)); println_Msg(checksumStr);`
- 過去案 `r121-ws-label-value-lines`（rejected）。単独 +24/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Share repeated WS flash-label plus RAM-text output pairs for game name and checksum. Preserve all label bytes, value buffers, line endings and remaining size/version/prompt output.
- 過去案 `r119-handheld-wait-prompt`（adopted）。単独 -28/+0 B、累積時 -28/+0 B（Flash/RAM）。Use the linked prompt/update/wait sequence at NGP, WS and Virtual Boy UI sites. The existing operations and order are identical. Prior: Previous menu string and geometry trials did not replace these three…

### 12. 6関数で `printBlankLine → printPressButtonPrompt` が連続

- [`Cart_Reader/GBM.ino:179`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/GBM.ino#L179) `gbmMenu`（466 B） `printBlankLine(); printPressButtonPrompt();`
- [`Cart_Reader/NES.ino:441`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/NES.ino#L441) `finishNesRomMenuRead`（22 B） `printBlankLine(); printPressButtonPrompt();`
- [`Cart_Reader/SFM.ino:178`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/SFM.ino#L178) `sfmGameOptions`（340 B） `printBlankLine(); printPressButtonPrompt();`
- 過去案 `r121-gbm-blankline-button-prompt`（rejected）。単独 未計測/未計測 B、累積時 未計測/未計測 B（Flash/RAM）。Share the GBM post-operation blank-line and press-button prompt. Leave the caller's updateDisplayAndWait in place so prompt display timing and wait behavior are unchanged.
- 過去案 `r120-save-verify-error-count`（adopted）。単独 -84/+0 B、累積時 -84/+0 B（Flash/RAM）。The r119 ELF already links the 52-byte showVerificationErrorCount routine. Share only its exact four operations. Preserve pass/fail captions, 32-bit counts and verification state. Previous work: r50 (+152/0)…

### 13. 同じ関数で引数を変えて `writeWord_SDA → writeWord_SCL` を反復

- [`Cart_Reader/MD.ino:2443`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/MD.ino#L2443) `finishOrStopEeprom_MD`（280 B） `writeWord_SDA(0x100000, 0x00); writeWord_SCL(0x100000, stop ? 0x01 : 0x00);`
- [`Cart_Reader/MD.ino:2448`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/MD.ino#L2448) `finishOrStopEeprom_MD`（280 B） `writeWord_SDA(0x100000, 0x01); writeWord_SCL(0x100000, 0x01);`
- [`Cart_Reader/MD.ino:2453`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/MD.ino#L2453) `finishOrStopEeprom_MD`（280 B） `writeWord_SDA(0x100000, 0x00); writeWord_SCL(0x100000, 0x00);`
- 表示した箇所に対応するファイル・関数名の台帳一致は0件。

### 14. 6関数で `setAddress_N64 → readN64WordsToBuffer` が連続

- [`Cart_Reader/N64.ino:2129`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/N64.ino#L2129) `readN64HeaderAndIdentity`（122 B） `setAddress_N64(romBase); readN64WordsToBuffer(64);`
- [`Cart_Reader/N64.ino:2640`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/N64.ino#L2640) `waitForFram`（106 B） `setAddress_N64(0x08000000); readN64WordsToBuffer(8);`
- [`Cart_Reader/N64.ino:4073`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/N64.ino#L4073) `backupAccessoryRange_N64`（120 B） `setAddress_N64(currByte); readN64WordsToBuffer(512);`
- 過去案 `r121-n64-address-buffer-read`（rejected）。単独 +8/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Share the address setup plus buffered word-read sequence across the N64 header, SRAM, FRAM and accessory paths. Preserve each address/count expression and all caller-side ALE-high, file-write and comparison…
- 過去案 `r117-n64-fram-full-patterns`（adopted）。単独 -24/-8 B、累積時 -24/-8 B（Flash/RAM）。Select one of three complete flash-resident eight-byte FlashRAM status patterns and compare once; preserve status commands, delay, reads, GPIO order and unknown-type result. memcmp_P is already linked in the…

### 15. 同じ関数で引数を変えて `display_Update → readHiRomBanks` を反復

- [`Cart_Reader/SNES.ino:1682`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/SNES.ino#L1682) `readROM_SNES`（1554 B） `display_Update(); readHiRomBanks(192, 224, &myFile);`
- [`Cart_Reader/SNES.ino:1696`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/SNES.ino#L1696) `readROM_SNES`（1554 B） `display_Update(); readHiRomBanks(240, 256, &myFile);`
- [`Cart_Reader/SNES.ino:1703`](https://github.com/fakkuyuu/cartreaderPC/blob/6074d0a64649a7a2eec429d32d9d5de1217cc310/Cart_Reader/SNES.ino#L1703) `readROM_SNES`（1554 B） `display_Update(); readHiRomBanks(240, 256, &myFile);`
- 過去案 `r121-snes-bus-output-pair`（rejected）。単独 +0/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Share the two adjacent SNES dataOut/controlOut_SNES sequences. Retain dataOut before controlOut_SNES and do not move or alter any NOP, delay, clock or register operation.
- 過去案 `r113-split-lorom-id`（adopted）。単独 -16/+0 B、累積時 -12/+0 B（Flash/RAM）。Share the two special 96-bank LoROM checksum comparisons for SD and PC layout selection.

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

- 推定 2 B、12 B × 2か所。`writeSdBufferBlock()` @ 0x14b46、`readSdBufferBlock()` @ 0x1621a

照合した台帳は1,079件。候補の完全差分IDが未確定の履歴は1件。投入時に現行台帳で正式な事前照合を行う。
