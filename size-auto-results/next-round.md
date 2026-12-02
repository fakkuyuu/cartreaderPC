# 次回のファーム容量調査

対象は `hw3-flash-off`。実測は Flash **192,996 B**、静的RAM **5,098 B**。[計測Run](https://github.com/fakkuyuu/cartreaderPC/actions/runs/46774753798/attempts/1)
測定した[ソース](https://github.com/fakkuyuu/cartreaderPC/tree/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader) の `Cart_Reader` ツリーは `b66dd189339097e54fe3b5b396fbd92d9bc6690c`。次回の共通親には作業ブランチの統合確定コミットを確認して使う。

## チャットに渡す依頼

> CartReaderPCの次回を担当してください。開始前に作業ブランチ experiment/size-reduction-phase2 の先端、現在の依頼とActionsを確認し、先約があればそのRunを報告してください。この資料と候補台帳を出発点に、HW3で実行される箇所をレビューし、16案を同じ確定版から各1ブランチ・1ソースコミットで実装してください。旧案との差と機能維持の根拠を記録し、台帳照合後、完全SHAと実測基準を登録してpush・Actions投入まで1回でお願いします。プロファイルは hw3-flash-off、auto_integrate は true、dry_run は false。Flash・静的RAMがともに増えず一方が減れば採用。Flash増が1〜32 BでRAM減がその2倍以上でも採用。エラー・CRC・ファイル名・SD/PC保存・単体操作・2M転送・GPIO順序・NOPを維持し、機種やビルド設定は変えません。累積Flashは3桁削減を目標にし、実測と区別してください。master反映・実機書込は行わず、計測Runのリンクを返してください。

## ソースで比較する箇所

リンク先で引数・分岐・エラー処理・I/O順を比較する。関数がELFに現れていても個々の行はビルド条件を確認する。以下の回数はソース上の回数。削減バイト数は実装後の計測で決まる。

### 1. 同じ関数で引数を変えて `write_prg_byte → dumpPRG16KiB` を反復

- [`Cart_Reader/NES.ino:2372`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/NES.ino#L2372) `readPRG`（7156 B） `write_prg_byte(0x5115, (i + 1) | 0x80); dumpPRG16KiB(base);`
- [`Cart_Reader/NES.ino:3018`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/NES.ino#L3018) `readPRG`（7156 B） `write_prg_byte(0xE800, i + 1); dumpPRG16KiB(base);`
- [`Cart_Reader/NES.ino:3241`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/NES.ino#L3241) `readPRG`（7156 B） `write_prg_byte(0x8000 | ((i << 10) & 0x7800) | ((i << 6) & 0x40), i); dumpPRG16KiB(base);`
- 過去案 `r101-nes-mapper19-init-loop`（independent_rejected）。単独 +42/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Parameterize the 64-write Mapper 19 RAM init loop for ROM/PRG-RAM reads and SRAM writes, preserving both addresses, values, extra write-enable strobe and subsequent transfer.
- 過去案 `r100-nes-mmc3-997-outer-value`（unchanged）。単独 +0/+0 B、累積時 未計測/未計測 B（Flash/RAM）。For mapper 997, compute the shared outer register value once and retain the existing write order.

### 2. 64関数で `println_Msg → display_Update` が連続

- [`Cart_Reader/Cart_Reader.ino:609`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/Cart_Reader.ino#L609) `printCRC`（関数内シンボルあり、関数単体サイズ不明） `println_Msg(tempCRC); display_Update();`
- [`Cart_Reader/N64.ino:245`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/N64.ino#L245) `showSaveReadP27_N64`（8 B） `println_Msg(label); display_Update();`
- [`Cart_Reader/WS.ino:786`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/WS.ino#L786) `writeWitchOS_WS`（関数内シンボルあり、関数単体サイズ不明） `println_Msg(F("Erasing OS...")); display_Update();`
- 表示した箇所に対応するファイル・関数名の台帳一致は0件。

### 3. 同じ関数で引数を変えて `write_prg_byte → dumpCHR8KiB` を反復

- [`Cart_Reader/NES.ino:3587`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/NES.ino#L3587) `readCHR`（4016 B） `write_prg_byte(0x5127, i); dumpCHR8KiB();`
- [`Cart_Reader/NES.ino:3951`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/NES.ino#L3951) `readCHR`（4016 B） `write_prg_byte(0x4100, (i & 0x08) << 3 | (i & 0x07)); dumpCHR8KiB();`
- [`Cart_Reader/NES.ino:4111`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/NES.ino#L4111) `readCHR`（4016 B） `write_prg_byte(0x8000 | ((i << 5) & 0x300) | (i & 0x07), i); dumpCHR8KiB();`
- 過去案 `r90-nes-bus-conflict-scan-helper`（rejected）。単独 +32/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Extract the identical 0x8000-byte PRG bus-conflict search/read-write loop shared by readPRG mapper 2/30 and readCHR mapper 3/29/66/70/148/152 into one noinline helper parameterized by base address and bank…
- 過去案 `r87-intpow-shifts`（rejected）。単独 +618/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Replace all active GB/NES int_pow(2, exponent) calls with same-width integer left shifts; preserve int_pow for optional cores.

### 4. 27関数で `display_Clear → println_Msg` が連続

- [`Cart_Reader/Cart_Reader.ino:1388`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/Cart_Reader.ino#L1388) `starting_letter`（310 B） `display_Clear(); println_Msg(F("[#] [A] [B] [C] [D] [E] [F]"));`
- [`Cart_Reader/MSX.ino:464`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/MSX.ino#L464) `readROM_MSX`（1268 B） `display_Clear(); println_Msg(FS(SharedFlashText::textROMSIZE0K));`
- [`Cart_Reader/WS.ino:337`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/WS.ino#L337) `showCartInfo_WS`（関数内シンボルあり、関数単体サイズ不明） `display_Clear(); println_Msg(FS(SharedFlashText::textCartInfo));`
- 過去案 `r119-handheld-wait-prompt`（adopted）。単独 -28/+0 B、累積時 -28/+0 B（Flash/RAM）。Use the linked prompt/update/wait sequence at NGP, WS and Virtual Boy UI sites. The existing operations and order are identical. Prior: Previous menu string and geometry trials did not replace these three…
- 過去案 `r112-direct-menu-hex-reader`（adopted）。単独 -112/+0 B、累積時 -112/+0 B（Flash/RAM）。Share 2/8-digit PC menu parsing including per-digit deadline, missing-byte substitution, and strtoul behavior.

### 5. 同じ関数で引数を変えて `PcConsole.print → PcConsole.println` を反復

- [`Cart_Reader/NES.ino:1831`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/NES.ino#L1831) `setRAMSize`（関数内シンボルあり、関数単体サイズ不明） `PcConsole.print(pgm_read_byte(&(RAM[i])) / 4); PcConsole.println(FS(SharedFlashText::unitK));`
- [`Cart_Reader/NES.ino:1866`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/NES.ino#L1866) `setRAMSize`（関数内シンボルあり、関数単体サイズ不明） `PcConsole.print(sizeEEP); PcConsole.println(FS(SharedFlashText::unitB));`
- [`Cart_Reader/NES.ino:1890`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/NES.ino#L1890) `setRAMSize`（関数内シンボルあり、関数単体サイズ不明） `PcConsole.print(pgm_read_byte(&(RAM[newramsize]))); PcConsole.println(FS(SharedFlashText::unitK));`
- 過去案 `r109-nes-pc-ram-unit`（adopted）。単独 -4/+0 B、累積時 -4/+0 B（Flash/RAM）。Reuse the existing space-prefixed KB unit in the PC save-size menu.
- 過去案 `r86-nes-size-navigation`（adopted）。単独 -20/+0 B、累積時 -20/+0 B（Flash/RAM）。Share ROM/RAM display-mode navigation and PC menu cleanup with exact original bounds and callback.

### 6. 16関数で `println_Msg → print_Msg` が連続

- [`Cart_Reader/Cart_Reader.ino:2027`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/Cart_Reader.ino#L2027) `aboutScreen`（180 B） `println_Msg(F("github.com/sanni")); print_Msg(F("2025 FW "));`
- [`Cart_Reader/NES.ino:1947`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/NES.ino#L1947) `printNESSettings`（198 B） `println_Msg(mapper); print_Msg(F("PRG SIZE: "));`
- [`Cart_Reader/WS.ino:339`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/WS.ino#L339) `showCartInfo_WS`（関数内シンボルあり、関数単体サイズ不明） `println_Msg(FS(SharedFlashText::textCartInfo)); print_Msg(FS(SharedFlashText::textGame));`
- 過去案 `r119-handheld-wait-prompt`（adopted）。単独 -28/+0 B、累積時 -28/+0 B（Flash/RAM）。Use the linked prompt/update/wait sequence at NGP, WS and Virtual Boy UI sites. The existing operations and order are identical. Prior: Previous menu string and geometry trials did not replace these three…
- 過去案 `r112-pc-control-mode-prefix`（adopted）。単独 -2/+0 B、累積時 -2/+0 B（Flash/RAM）。Share the prefix for four control-mode lines. Preserve the original bytes and newline-triggered console flush.

### 7. 同じ関数で引数を変えて `setAddress_N64 → readWord_N64` を反復

- [`Cart_Reader/N64.ino:4090`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/N64.ino#L4090) `setGamesharkFlashProtection_N64`（150 B） `setAddress_N64(0x1EF03044); readWord_N64();`
- [`Cart_Reader/N64.ino:4096`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/N64.ino#L4096) `setGamesharkFlashProtection_N64`（150 B） `setAddress_N64(0x1EE00830); readWord_N64();`
- [`Cart_Reader/N64.ino:4102`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/N64.ino#L4102) `setGamesharkFlashProtection_N64`（150 B） `setAddress_N64(lastAddress); readWord_N64();`
- 表示した箇所に対応するファイル・関数名の台帳一致は0件。

### 8. 9関数で `println_Msg → updateDisplayAndWait` が連続

- [`Cart_Reader/GB.ino:1006`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/GB.ino#L1006) `getCartInfo_GB`（関数内シンボルあり、関数単体サイズ不明） `println_Msg(F("cart and try again")); updateDisplayAndWait();`
- [`Cart_Reader/SNES.ino:818`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/SNES.ino#L818) `getCartInfo_SNES`（関数内シンボルあり、関数単体サイズ不明） `println_Msg(F("or powercycle if SA1")); updateDisplayAndWait();`
- [`Cart_Reader/SV.ino:473`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/SV.ino#L473) `writeROM_SV`（関数内シンボルあり、関数単体サイズ不明） `println_Msg(F("Finished successfully")); updateDisplayAndWait();`
- 過去案 `r120-gb-gba-header-retry-prompt`（adopted）。単独 -18/+0 B、累積時 -18/+0 B（Flash/RAM）。Replace four calls at each site with one shared block. Retain distinct errors, recovery text, wait and GB retry behavior. Previous work: GBA and GB header candidates optimized validation and names. This is the…
- 過去案 `r119-snes-sfm-corrupt-header-display`（adopted）。単独 -26/+0 B、累積時 -26/+0 B（Flash/RAM）。Share the identical three-line corrupt-header display and screen clear; retain caller-specific prompts and error resets. Prior: Earlier header trials focused on checksum or text parsing, not the error display.

### 9. 同じ関数で引数を変えて `print_Msg → println_Msg` を反復

- [`Cart_Reader/SFM.ino:691`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/SFM.ino#L691) `getCartInfo_SFM`（関数内シンボルあり、関数単体サイズ不明） `print_Msg(FS(FSTRING_NAME)); println_Msg(romName);`
- [`Cart_Reader/SFM.ino:702`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/SFM.ino#L702) `getCartInfo_SFM`（関数内シンボルあり、関数単体サイズ不明） `print_Msg(romSize); println_Msg(F("Mbit "));`
- [`Cart_Reader/SFM.ino:717`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/SFM.ino#L717) `getCartInfo_SFM`（関数内シンボルあり、関数単体サイズ不明） `print_Msg(sramSize); println_Msg(F("Kbit"));`
- 過去案 `r119-snes-sfm-corrupt-header-display`（adopted）。単独 -26/+0 B、累積時 -26/+0 B（Flash/RAM）。Share the identical three-line corrupt-header display and screen clear; retain caller-specific prompts and error resets. Prior: Earlier header trials focused on checksum or text parsing, not the error display.

### 10. 7関数で `dataOut → controlOut_SNES` が連続

- [`Cart_Reader/SNES.ino:1427`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/SNES.ino#L1427) `writeSnesRegister_SNES`（44 B） `dataOut(); controlOut_SNES();`
- [`Cart_Reader/SNES.ino:2024`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/SNES.ino#L2024) `eraseSRAM`（196 B） `dataOut(); controlOut_SNES();`
- [`Cart_Reader/SV.ino:588`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/SV.ino#L588) `writeCheck_SV`（68 B） `dataOut(); controlOut_SNES();`
- 過去案 `r100-snes-clock-disable`（independent_improvement）。単独 -10/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Share conditional CPU clock shutdown in SRAM write and erase paths.

### 11. 同じ関数で引数を変えて `println_Msg → display_Update` を反復

- [`Cart_Reader/SV.ino:389`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/SV.ino#L389) `writeROM_SV`（関数内シンボルあり、関数単体サイズ不明） `println_Msg(F("File must be 1MB")); display_Update();`
- [`Cart_Reader/SV.ino:418`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/SV.ino#L418) `writeROM_SV`（関数内シンボルあり、関数単体サイズ不明） `println_Msg(FS(SharedFlashText::textEraseFailed)); display_Update();`
- [`Cart_Reader/SV.ino:461`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/SV.ino#L461) `writeROM_SV`（関数内シンボルあり、関数単体サイズ不明） `println_Msg(F("Verify failed")); display_Update();`
- 過去案 `r115-sv-write-pack-signature`（rejected）。単独 +10/-4 B、累積時 未計測/未計測 B（Flash/RAM）。Keep the BS-X checksum format and expected ID in flash. Preserve the read expressions, uppercase checksum text and error handling.

### 12. 6関数で `printBlankLine → printPressButtonPrompt` が連続

- [`Cart_Reader/GBM.ino:179`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/GBM.ino#L179) `gbmMenu`（466 B） `printBlankLine(); printPressButtonPrompt();`
- [`Cart_Reader/NES.ino:441`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/NES.ino#L441) `finishNesRomMenuRead`（22 B） `printBlankLine(); printPressButtonPrompt();`
- [`Cart_Reader/SFM.ino:178`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/SFM.ino#L178) `sfmGameOptions`（340 B） `printBlankLine(); printPressButtonPrompt();`
- 過去案 `r120-save-verify-error-count`（adopted）。単独 -84/+0 B、累積時 -84/+0 B（Flash/RAM）。The r119 ELF already links the 52-byte showVerificationErrorCount routine. Share only its exact four operations. Preserve pass/fail captions, 32-bit counts and verification state. Previous work: r50 (+152/0)…

### 13. 同じ関数で引数を変えて `myFile.print → myFile.println` を反復

- [`Cart_Reader/NGP.ino:256`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/NGP.ino#L256) `scanChip_NGP`（関数内シンボルあり、関数単体サイズ不明） `myFile.print(F("Name: ")); myFile.println(romName);`
- [`Cart_Reader/NGP.ino:260`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/NGP.ino#L260) `scanChip_NGP`（関数内シンボルあり、関数単体サイズ不明） `myFile.print(FS(ngpAppVersionLabel)); myFile.println(ngpRomVersion);`
- [`Cart_Reader/NGP.ino:268`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/NGP.ino#L268) `scanChip_NGP`（関数内シンボルあり、関数単体サイズ不明） `myFile.print(F("Chip device ID : 0x")); myFile.println(utoa(deviceID, hexId, 16));`
- 過去案 `r119-ngp-chip-id-line`（rejected）。単独 +0/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Share the diagnostic label, lower-case unpadded base-16 conversion and line ending for both chip IDs. Prior: R115 removed String concatenation from the two lines. This shares their post-R115 implementation.
- 過去案 `r118-ngp-report-remaining-lines`（adopted）。単独 +0/-50 B、累積時 +0/-50 B（Flash/RAM）。Only the remaining two RAM literals move to the existing flash println overload (50 bytes including NULs before pooling). Text, number of lines, storage routing and unknown-size handling are preserved. Prior…

### 14. 6関数で `setAddress_N64 → readN64WordsToBuffer` が連続

- [`Cart_Reader/N64.ino:2129`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/N64.ino#L2129) `readN64HeaderAndIdentity`（122 B） `setAddress_N64(romBase); readN64WordsToBuffer(64);`
- [`Cart_Reader/N64.ino:2640`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/N64.ino#L2640) `waitForFram`（106 B） `setAddress_N64(0x08000000); readN64WordsToBuffer(8);`
- [`Cart_Reader/N64.ino:4073`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/N64.ino#L4073) `backupAccessoryRange_N64`（120 B） `setAddress_N64(currByte); readN64WordsToBuffer(512);`
- 過去案 `r117-n64-fram-full-patterns`（adopted）。単独 -24/-8 B、累積時 -24/-8 B（Flash/RAM）。Select one of three complete flash-resident eight-byte FlashRAM status patterns and compare once; preserve status commands, delay, reads, GPIO order and unknown-type result. memcmp_P is already linked in the…
- 過去案 `r115-n64-header-crc-field`（rejected）。単独 +4/+0 B、累積時 未計測/未計測 B（Flash/RAM）。Format four bytes of the buffered big-endian CRC1 in order; the final eight hexadecimal characters and terminator match.

### 15. 同じ関数で引数を変えて `print_Msg → println_Msg` を反復

- [`Cart_Reader/WS.ino:341`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/WS.ino#L341) `showCartInfo_WS`（関数内シンボルあり、関数単体サイズ不明） `print_Msg(FS(SharedFlashText::textGame)); println_Msg(romName);`
- [`Cart_Reader/WS.ino:358`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/WS.ino#L358) `showCartInfo_WS`（関数内シンボルあり、関数単体サイズ不明） `print_Msg(sramSize); println_Msg(F(" Kb"));`
- [`Cart_Reader/WS.ino:367`](https://github.com/fakkuyuu/cartreaderPC/blob/e3988bd2a8bbde9bcab920fbd5ef9f2e50aa1998/Cart_Reader/WS.ino#L367) `showCartInfo_WS`（関数内シンボルあり、関数単体サイズ不明） `print_Msg(FS(FSTRING_CHECKSUM)); println_Msg(checksumStr);`
- 過去案 `r119-handheld-wait-prompt`（adopted）。単独 -28/+0 B、累積時 -28/+0 B（Flash/RAM）。Use the linked prompt/update/wait sequence at NGP, WS and Virtual Boy UI sites. The existing operations and order are identical. Prior: Previous menu string and geometry trials did not replace these three…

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

- `_Z7readPRGb` 7156 B（`t`）
- `_Z7readCHRb` 4016 B（`t`）
- `_Z7gbxMenuv` 3894 B（`t`）
- `_ZL20handlePcMenuInputR82chRbRh` 3610 B（`t`）
- `_Z7gbaMenuv` 3094 B（`t`）
- `_Z7nesMenuv` 2838 B（`t`）
- `_Z14getCartInfo_MDv` 2792 B（`t`）
- `_Z6gbMenuv` 2738 B（`t`）

完全一致の機械語列は1件。呼出しの仮定を置いた推定上位を示す。

- 推定 2 B、12 B × 2か所。`writeSdBufferBlock()` @ 0x14b32、`readSdBufferBlock()` @ 0x161f6

照合した台帳は1,063件。候補の完全差分IDが未確定の履歴は1件。投入時に現行台帳で正式な事前照合を行う。
