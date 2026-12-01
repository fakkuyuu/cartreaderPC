# 第117回 サイズ削減候補（独立16案）

## 基準・投入条件

- Repository: `fakkuyuu/cartreaderPC`
- 作業ブランチ: `experiment/size-reduction-phase2`
- 共通の親・基準: `f26fc21ca8494c3193b1bf26a834f8164a7e4568`
- 基準実測: **Flash 194,478 B / 静的RAM 5,379 B**。第116回は12採用、4不採用、保留0。
- 第116回最終計測ソース `cdca6aa032553ef0a19dc6008faed065a9adcc47` と確定コミットの `Cart_Reader` ツリーは一致。
- 第116回Run: https://github.com/fakkuyuu/cartreaderPC/actions/runs/46547833752
- Profile: `hw3-flash-off`; `auto_integrate: true`; `dry_run: false`; `endpoints_only` は使用しない。
- 各候補は共通親の直接の子で、1ブランチ・既存ソース変更1コミット。全候補を独立レビュー後に `reviewed: true` とした。
- 採用条件はFlash・静的RAMとも非増加、少なくとも一方が減少。独立・累積計測、HW3/HW5 CI、PC回帰と自動統合は既存Actionsに委ねる。
- **Flash合計100 B以上の削減を狙う選定であり、削減実測や採用数の予告ではない。** 今回のAVRサイズは未測定、実機も未試験。

## 16案と独立コミット

| # | 候補 | 完全SHA | 変更 |
|---:|---|---|---|
| 1 | `r117-pc-frame-header` | `8f4f1af8c9c40668baa3447197f66d86fbbcafc9` | PC通信の5経路でCRPCヘッダー送信を共通化。CRC・シーケンス・payload順を維持。 |
| 2 | `r117-pc-rooted-260-path` | `12d223579bb5ce32d8ead5c6c809114435d2383a` | 物理SDのmkdir・exists・removeで260バイト固定の絶対パス生成を共通化。 |
| 3 | `r117-pc-retry-overload` | `bea038c37078c40d2bef98cfcbe8ef383e2f2d65` | 2M転送の旧bool版を既存RetryProfile版へ委譲し、検査と成功時の状態更新を共有。 |
| 4 | `r117-auto-name-table` | `a958ad92f0f2181fba0a9e506a68ad8aab6240be` | 単体操作の9機種名をFlashポインタ表で取得し、範囲外は従来どおりOFF。 |
| 5 | `r117-pc-wire-word-unroll` | `97d12f11ee0e6a3dfcffbdbedb7ed23d25040de6` | PC通信の32ビット値を固定シフトで読み書きし、little-endianの全バイトを維持。 |
| 6 | `r117-gba-output-name-helper` | `9ef2feb0ee334d6a69d686e7557ab304e8d6320d` | GBA ROM出力名を既存の共通フォーマッタで生成し、長さ制限とエラー順を維持。 |
| 7 | `r117-nes-save-name-helper` | `ec215cb525c606c14588585609a58f8b7d942018` | NES SAVEのファイル名を既存の共通フォーマッタで生成し、全DB名と再試行を維持。 |
| 8 | `r117-n64-fram-full-patterns` | `49d45c3c027ce65a783352ea33877fb7c5b57f73` | N64 FlashRAM応答を3種類の完全なFlash上パターンから選んで1回比較。 |
| 9 | `r117-nes-hex-casefold` | `bcc5406b209111c6bfc8c66241ff4778118830fa` | NESヘッダーの16進変換で英字の大小判定を共有し、不正文字の扱いを維持。 |
| 10 | `r117-browser-empty-fixed-copy` | `02a4100703aa77d8d3419c5db89a89a7476f70a4` | 空フォルダの固定表示をFlashから直接コピーし、可変長のファイル表示は維持。 |
| 11 | `r117-gba-padding-one-format` | `b293dd51350e85c3525f1e7c30cb78af6764752f` | GBA padding表示を1回のFlash書式展開で生成し、同じ26バイトのRAMバッファに格納。 |
| 12 | `r117-sfm-menu-signature-flash` | `bb21030adb39268eb23cfab3372f909c2107e363` | SFMメニュー識別の12バイト定数をFlashへ置き、全12回のバス読出を維持。 |
| 13 | `r117-ws-fixed-cart-name-copy` | `4a39e6e5512c65c3deef9253ab179dc8738b8fa1` | WonderSwanの短いメーカー名と固定長カートIDをコピーして同じROM名を生成。 |
| 14 | `r117-md-sonic-existing-prefix` | `2bd61d88c5585a072199e21d8ffc4af550e81497` | MDのSonic 1・3判定に既存のFlash文字列比較を使い、判定優先順を維持。 |
| 15 | `r117-msx-save-name-formatter` | `65e15df88bca19dad5077efabc1ed210357a2756` | MSX SRAMのファイル名を既存の共通フォーマッタで生成。 |
| 16 | `r117-ngp-license-selected-prefix` | `6d2085f8f97b0d3c2f1c1f1c6fa72473a680cc0b` | NGP署名の先頭から接頭辞を選び、共通末尾を1回だけ照合。 |

## 対象関数・旧案との差・削減仮説

### r117-pc-frame-header

- Branch: `experiment/size-r117-pc-frame-header`
- Target: `Cart_Reader/PcStorage.cpp: pc-frame-header`
- Functions: `writeFrameHeader`, `PcLink::call`, `notifyPayload`, `PcLink::streamWritePair`, `sendEmptyControlRequest`, `echoTest`
- 仮説: Five send paths duplicate the fixed magic/header write and CRC setup. One out-of-line writer can remove duplicated header loops and caller header arrays; returned CRC continues into the unchanged payload loops. This is a Flash-reduction hypothesis, not a measured delta.
- 旧案からの変更: The accepted round113 change only shared empty request frames. This implementation shares only sending the header across five existing paths; unlike the rejected round113 receive-header helper it has no deadlines, output references, receive-loop or error-path changes.
- 関連過去候補: r113-control-empty-send (`82373be891c62a52098d2ec806cf223e10cbc818`): 独立 Flash -86 B / RAM +0 B。
- 関連過去候補: r113-control-header-receive (`cfaed5b32567ab5f99f50a460f9db00bc8374308`): 独立 Flash +112 B / RAM +0 B。

### r117-pc-rooted-260-path

- Branch: `experiment/size-r117-pc-rooted-260-path`
- Target: `Cart_Reader/PcStorage.cpp: pc-rooted-260-path`
- Functions: `makeRootedSdPath260`, `HybridSdFs::mkdir`, `HybridSdFs::exists`, `HybridSdFs::remove`
- 仮説: The three callers all use exactly 260 bytes; a two-argument out-of-line helper removes variable-capacity argument setup and duplicated strlen/copy work in source. Size benefit remains to be measured.
- 旧案からの変更: Read the original rejected r110 diff. Its helper accepted a variable capacity and also served the 64-byte chdir path. This candidate specializes the helper to the three 260-byte callers, keeps chdir untouched, and forces only the shared helper out of line, avoiding the extra capacity parameter and mixed-size call sites.
- 関連過去候補: r110-physical-sd-rooted-path (`fccf139669d1393dab9e3973ab3594f864ab418b`): 独立 Flash +6 B / RAM +0 B。

### r117-pc-retry-overload

- Branch: `experiment/size-r117-pc-retry-overload`
- Target: `Cart_Reader/PcStorage.cpp: pc-retry-overload`
- Functions: `PcFsFile::romRetry2M`
- 仮説: The existing two overloads duplicate five eligibility checks and the successful pos/size update. Forwarding exposes this common code to the linker without a new public interface or transport protocol.
- 旧案からの変更: New implementation target; no same-function prior candidate found in the 996-entry ledger.

### r117-auto-name-table

- Branch: `experiment/size-r117-auto-name-table`
- Target: `Cart_Reader/ZZ_StandaloneAuto.ino: auto-name-table`
- Functions: `standaloneName`
- 仮説: Round116 auto-final inlines standaloneName into standaloneDisplayName and standaloneTarget, which read the 18 B initialized-RAM pointer table CSWTCH.2759 at SRAM address 0x0370. The explicit PROGMEM pointer table targets that existing SRAM allocation. Generated control flow and actual Flash/RAM deltas remain unmeasured.
- 旧案からの変更: r104 reused label storage but retained standaloneName dispatch. This changes dispatch for name lookup, analogous to but distinct from r113 which indexed read-menu titles. No behavior or settings table is removed.
- 関連過去候補: r104-standalone-mode-names (`047dacbbe2c1e08757008d4092965c3e49e7bc32`): 独立 Flash -82 B / RAM +0 B。
- 関連過去候補: r113-auto-read-title-table (`334d49b1f0106c92f4a522ac9c9dcb635a00d1bb`): 独立 Flash -46 B / RAM +0 B。

### r117-pc-wire-word-unroll

- Branch: `experiment/size-r117-pc-wire-word-unroll`
- Target: `Cart_Reader/PcStorage.cpp: pc-wire-word-unroll`
- Functions: `PcLink::put32`, `PcLink::get32`
- 仮説: The round116 final code already implements the original fixed eight-bit shifts as register moves. Explicit four-byte loads/stores aim to remove loop comparisons and branches, and the get32 temporary-register saves/restores (r14-r17). File offsets, baud values, timestamps and 2M block headers retain their exact little-endian bytes. Savings are unmeasured.
- 旧案からの変更: New implementation target; the ledger has no prior put32/get32 candidate. Arithmetic is explicit and independent of host endianness or alignment.

### r117-gba-output-name-helper

- Branch: `experiment/size-r117-gba-output-name-helper`
- Target: `Cart_Reader/GBA.ino: gba-output-name-helper`
- Functions: `createRomFile_GBA`
- 仮説: Reuse already-linked code to remove private variadic argument preparation and a RAM format string.
- 旧案からの変更: Extend the retained common formatter to the previously untouched ROM creation caller; round116 changed checksum and log names.
- 関連過去候補: r116-checksum-log-name-formatter (`1833863eaf7bd89a8b483d6d7d0fca7f6c535a87`): 独立 Flash -54 B / RAM +0 B。

### r117-nes-save-name-helper

- Branch: `experiment/size-r117-nes-save-name-helper`
- Target: `Cart_Reader/NES.ino: nes-save-name-helper`
- Functions: `CreateRAMFileInSD`
- 仮説: The helper now retained after round116 removes the per-caller variadic setup as well as the private format.
- 旧案からの変更: The rejected patch moved two formats into PROGMEM but kept separate variadic calls; this changes only the filename to the existing common helper and leaves the directory formatter untouched.
- 関連過去候補: r114-nes-save-file-formats (`8577a0d2601b7593dc39b54cae7593f003234218`): 独立 Flash +0 B / RAM -22 B、累積Flash +6 B。

### r117-n64-fram-full-patterns

- Branch: `experiment/size-r117-n64-fram-full-patterns`
- Target: `Cart_Reader/N64.ino: n64-fram-full-patterns`
- Functions: `waitForFram`
- 仮説: memcmp_P is already linked in the active NGP core; 16 additional constant bytes trade against stack initialization/mutation code and 8 initialized SRAM bytes.
- 旧案からの変更: One complete memcmp_P replaces the failed five-byte prefix plus three scalar comparisons, while eliminating mutable pattern initialization.
- 関連過去候補: r115-n64-fram-response-fields (`2a44b87ca600907cfd95a87183453ebe212fd102`): 独立 Flash +4 B / RAM -8 B。
- 関連過去候補: r108-n64-fram-status-template (`423b676ef47d737ebcfd3b7b5b99e0451aef4520`): 独立 Flash -54 B / RAM -16 B。

### r117-nes-hex-casefold

- Branch: `experiment/size-r117-nes-hex-casefold`
- Target: `Cart_Reader/Cart_Reader.ino: nes-hex-casefold`
- Functions: `nesHexDigit`, `decodeNesHeader`
- 仮説: Replace separate uppercase/lowercase bounds with one unsigned six-value range.
- 旧案からの変更: No nesHexDigit/decodeNesHeader patch was found in the ledger; share the two letter ranges without a table.

### r117-browser-empty-fixed-copy

- Branch: `experiment/size-r117-browser-empty-fixed-copy`
- Target: `Cart_Reader/Cart_Reader.ino: browser-empty-fixed-copy`
- Functions: `fileBrowser`
- 仮説: Avoid fixed-label vararg setup and initialized RAM literal; the full constant plus NUL fits the existing row.
- 旧案からの変更: Isolate only the fixed label and use strcpy_P with a proven bound; the old patch also rewrote variable-length row labels and used bounded strlcpy_P.
- 関連過去候補: r112-browser-bounded-row-labels (`f77d09bca8c80d7f556d85fad88b22265a56967a`): 独立 Flash +10 B / RAM -12 B。

### r117-gba-padding-one-format

- Branch: `experiment/size-r117-gba-padding-one-format`
- Target: `Cart_Reader/GBA.ino: gba-padding-one-format`
- Functions: `showRomPadding_GBA`
- 仮説: Remove template initialization and the 32-bit hex-call setup while retaining a complete RAM string for identical display wrapping; formatting cost still requires measurement.
- 旧案からの変更: Replace the old memcpy_P plus formatFixedHex plus parenthesis repair with one already-linked sprintf_P call.
- 関連過去候補: r111-gba-padding-message-template (`120c434adb28578fc1a3f3491802300b54cdbd0f`): 独立 Flash +2 B / RAM -26 B。

### r117-sfm-menu-signature-flash

- Branch: `experiment/size-r117-sfm-menu-signature-flash`
- Target: `Cart_Reader/SFM.ino: sfm-menu-signature-flash`
- Functions: `getGames`
- 仮説: Avoid the automatic-array initialization and RAM-resident constant; the existing comparison loop changes only its constant-byte load.
- 旧案からの変更: New transformation at this site. Prior SFM candidates shared menu flow or bank loops; none moved the local menu signature table.

### r117-ws-fixed-cart-name-copy

- Branch: `experiment/size-r117-ws-fixed-cart-name-copy`
- Target: `Cart_Reader/WS.ino: ws-fixed-cart-name-copy`
- Functions: `getCartInfo_WS`
- 仮説: Remove vararg formatting and generic destination rescanning/truncation logic; maximum complete name is seven bytes plus NUL, below the unchanged 17-byte bound.
- 旧案からの変更: The rejected round113 implementation called generic strlcpy and strlcat with length 17. This implementation uses one short source cursor and a compile-time four-byte copy, using the decoder bounds established in round116.
- 関連過去候補: r113-ws-rom-name-join (`6512ab4687d2cc449bfb9f367114df2d36dc5d97`): 独立 Flash +78 B / RAM -4 B。

### r117-md-sonic-existing-prefix

- Branch: `experiment/size-r117-md-sonic-existing-prefix`
- Target: `Cart_Reader/MD.ino: md-sonic-existing-prefix`
- Functions: `getCartInfo_MD`, `mdIdHasPrefix`
- 仮説: Move 43 raw string bytes out of initialized RAM while reusing an existing matcher rather than adding separate libc comparison paths; measured aligned savings remain Actions responsibility.
- 旧案からの変更: Round111 changed to strncmp_P/strcmp_P. This candidate routes the comparisons through the already present mdIdHasPrefix loop, removing bound arguments and retaining exact Sonic3 matching because the 14-byte input is explicitly terminated.
- 関連過去候補: r111-md-sonic-one-three-id-flash (`7b92c3a81014a5f675f118ceb22bce1c0b7de711`): 独立 Flash +8 B / RAM -42 B。

### r117-msx-save-name-formatter

- Branch: `experiment/size-r117-msx-save-name-formatter`
- Target: `Cart_Reader/MSX.ino: msx-save-name-formatter`
- Functions: `readRAM_MSX`, `setOutputFileName`
- 仮説: Replace two string operations with one existing formatter; romName contains at most 21 characters plus NUL and FILENAME_LENGTH is 100, so bounded formatting cannot truncate any originally representable name.
- 旧案からの変更: Round115 only moved the extension and directory format to flash while retaining strcpy+strcat. This candidate shares the existing formatter and does not change the directory-format path.
- 関連過去候補: r115-msx-sram-path-constants (`5e73410ff5c32c1b427bb27f162e8d4cd639121d`): 独立 Flash +26 B / RAM -12 B。

### r117-ngp-license-selected-prefix

- Branch: `experiment/size-r117-ngp-license-selected-prefix`
- Target: `Cart_Reader/NGP.ino: ngp-license-selected-prefix`
- Functions: `getCartInfo_NGP`
- 仮説: The two leading characters are disjoint; choosing a prefix does not broaden acceptance and saves a duplicate comparison site versus the failed factoring approach, while replacing 58 literal bytes with 40.
- 旧案からの変更: Round114 factored the suffix but retained three memcmp_P call sites. This candidate chooses the only possible prefix before comparison and has two call sites, matching the original call-site count while sharing the suffix.
- 関連過去候補: r114-ngp-license-signature (`6bffcfa8decd17af6e0a1dc03c41d6ca20f278d5`): 独立 Flash +4 B / RAM +0 B。

## 台帳とレビュー

`experiment/size-measurement-results` をfetchし、`git show` で `size-measurements/candidate-ledger.json` の実体を確認した。台帳は996件、差分identity完備995件、不完全1件。不完全な1件は古い `parallel-038-baseline` / `baseline-repeat` の基準との空差分であり、全履歴の完全識別を主張しない。

正式な `size-candidate-ledger.py precheck` により **16件中16件 eligible、全件 `new`、同一コミット・同一パッチ検出0件**。関連する既出関数は旧差分・測定結果を読み、再投入との差を上記に記載した。同一差分の再投入はない。Actionsでの再照合を最終判定とする。

実装者とは別の担当がソースを照合し、バッファ上限、エラー分岐、CRC、ファイル名、SD/PC分岐、単体操作、2M転送、定義順と対象プロファイルでの到達性を確認した。候補間の適用競合も隔離indexで確認した。Config.h、機種有効化、コンパイラ設定、GPIO順序、必要NOPの変更はない。

### 実行したホスト等価検証

- PCヘッダー: 16,128組のoperation/sequence/lengthで全バイトとCRCが一致。CRC16既知ベクトル `123456789 -> 0x29B1`。
- PC32ビットワード: 1,000,000値、非整列offset 0..7でbyte順・canaryを確認。
- 物理SDパス: 903件、長さ0..300・slash/dot/plain・容量境界。2M overload: 864件で戻り値・状態・全引数一致。単体名はuint8_t全256値。
- NES16進変換: 全256バイト・全65,536組の2バイト入力。N64状態: 26,112件、読出・コマンド・GPIO最終状態のtrace一致。
- GBA/NES出力名: 15,408件、長さ0..320・非ASCII・切詰めと終端。GBA表示: 全256値。空フォルダ表示は7x20バイトの全配列一致。
- NGP署名: 24,338件。SFM署名: 4,073件と12回読出trace。MD識別: 87,046件とSonic2 mapper命令trace。
- WS: 全256メーカー x 256カートID x 2属性 = 131,072組。MSX名: 15,610件。
- 元・候補ソースから抽出したC++をASan/UBSan付きで検証。共通処理側はsigned/unsigned char両方で成功。LSANだけ実行環境のptrace制約で無効。
- ローカルAVRの16ビルド、実機書込みは行っていない。ホスト検証はAVRコンパイル・実測・実機試験の代替ではない。

### 第116回 auto-final の解析根拠

第116回Runのartifact `auto-integration-1`（ID `15440647355`）を取得し、`auto-final-symbols.json`、`auto-final-nm.txt`、`auto-final-disassembly.txt` の対象部分と最終ビルドログを確認した。`integration.json` の最終値と `auto-final-build.log` の出力は、どちらも **Flash 194,478 B / 静的RAM 5,379 B** で一致している。

| 対象 | 第116回最終シンボルサイズ | 逆アセンブルで確認した構造 |
|---|---:|---|
| `PcLink::put32` | 22 B | 4バイトstoreのループ比較・分岐が残る。固定8ビットshiftは既にregister moveへ変換されている。 |
| `PcLink::get32` | 50 B | 逆順loadループとr14～r17のpush/popが残る。 |
| `setOutputFileName` | 52 B | 上限100バイトの `snprintf_P` に渡す引数設定を共通化した関数。最終コードに5箇所の呼出がある。 |
| `nesHexDigit` | 40 B | 数字・英大文字・英小文字を個別に範囲判定し、不正文字には0xFFを返す。 |
| `decodeNesHeader` | 92 B | NESヘッダーの2文字ずつの変換に共通デコーダを使用する。 |
| `waitForFram` | 146 B | 8バイトのexpected定数を初期化RAMからstackへコピーし、変更後に `memcmp` する。 |
| `showRomPadding_GBA` | 66 B | 26バイトの初期化copy、`formatFixedHex` 呼出、閉じ括弧の復元が残る。 |
| `standaloneDisplayName` / `standaloneTarget` | 72 B / 262 B | inline化された名前取得に、SRAM上のポインタ表を `ld/ldd` で読み出すコードが含まれる。 |
| `ngpMenu` | 938 B | 共通の `__prologue_saves__ + 2` と `__epilogue_restores__ + 2` を使用する。 |

`setOutputFileName` の5呼出箇所は `createFolder`、`createDbSaveFolder`、`save_log` と、GB/GBAのチェックサム処理がinline化された `gbMenu` / `gbaMenu` 内にある。今回のGBA・NES・MSX案は、このリンク済み関数の呼出元を増やす。

`standaloneName` 自体には独立したサイズ付き関数シンボルがないため、固有の関数サイズは割り当てない。包含関数が読むSRAMアドレス0x0370以降は、nmで確認した初期化データ `CSWTCH.2759`（18 B、ELFアドレス0x800370）に一致する。明示的なPROGMEM表にする案には、この既存RAM表という具体的な対象がある。実際のFlash・RAM差分は第117回の計測で判定する。

上表は**第116回の最終基準に存在するサイズと構造**であり、第117回の削減実測ではない。シンボルサイズの合計とELFセクションの容量は必ずしも一致しない。第116回NGP状態表示の独立Flash±0 B/RAM−12 Bと累積Flash−70 B/RAM−12 Bは実測記録で確認し、最終コードの共通prologue/epilogueも確認した。ただし直前trialの逆アセンブルとの比較は行っていない。関数名の再登場だけを除外理由にはしていない。

## 公開時の安全条件

候補16ブランチと依頼コミットを送る前に作業ブランチ先端・現在の依頼・進行中Actionsを再確認する。別担当のround117があれば上書きしない。依頼コミットの `Cart_Reader` ツリーは基準と同一に保ち、候補の累積採否と自動統合はActionsだけで行う。`master` 更新、force-push、実機書込みは行わない。
