# 第39段階の計測結果

独立計測は公開コミット 20959ff4fa74442c312ab27c2d659053d7187e18 の manifest と prepare.ps1 を使用。基準 7e24922cfdf93163fbc406984f0c0e18c7cfafa7 は第37段階ファームとSD Autoを含む。第40段階の起点は [確定ソース 8e2d3dbe](https://github.com/fakkuyuu/cartreaderPC/tree/8e2d3dbe5bd9956bad2edede8d400a0b6de7ea8f)。ブランチは experiment/speed-standalone-sd-phase39-selected。採用1件につき1コミット。

Windows Portable V15.5・AVR GCC 15.2・SdFat 2.3.0・SPI_DRIVER_SELECT=3・OPTION_VERBOSE_PROFILE=0、前段のFAST設定。リンク時に --relax とマップ出力を両方指定。Flashは .text+.data、静的RAMは Arduinoの報告と同じ .data+.bss+.noinit。第37段階 194066/4934、第38段階 194298/4926 を再現。以下はすべて基準からの独立測定。

| 構成 | Flash B | 静的RAM B | Flash差 B | RAM差 B |
|---|---:|---:|---:|---:|
| baseline37 | 194066 | 4934 | 0 | 0 |
| baseline38 | 194298 | 4926 | 232 | -8 |
| 01-db-suffix | 194072 | 4926 | 6 | -8 |
| 02-rom-folder | 194038 | 4934 | -28 | 0 |
| 03-print | 194042 | 4934 | -24 | 0 |
| 04-println | 194092 | 4934 | 26 | 0 |
| 05-nes-conflict | 194168 | 4934 | 102 | 0 |
| 06-nes-mapper37 | 194072 | 4934 | 6 | 0 |
| 07-nes-outer | 194130 | 4934 | 64 | 0 |
| 08-nes-masked | 194116 | 4934 | 50 | 0 |
| 09-nes-stride | 194046 | 4934 | -20 | 0 |
| 10-pc-header | 194130 | 4934 | 64 | 0 |
| 11-root-path | 194052 | 4934 | -14 | 0 |
| 12-sd-init | 194066 | 4934 | 0 | 0 |
| 13-nes-fixed-stride | 194094 | 4934 | 28 | 0 |
| 14-nes-outer-local | 194066 | 4934 | 0 | 0 |
| 15-pc-header-bytes | 194102 | 4934 | 36 | 0 |
| 16-revised-combined | 194130 | 4934 | 64 | 0 |
## 累積計測

| 追加した候補 | Flash B | 静的RAM B | 直前からのFlash差 B |
|---|---:|---:|---:|
| 02-ROMフォルダ判定 | 194038 | 4934 | −28 |
| 03-数値表示 | 194014 | 4934 | −24 |
| 09-NES PRGバンクのストライド | 193998 | 4934 | −16 |
| 11-SDルートパス | 193984 | 4934 | −14 |

01はRAMを8 B減らす代わりにFlashが6 B増えたため除外。12と14は容量差なし。16は+64 B。HW3確定版は第37段階比−82 B/±0 B、第38段階比−314 B/+8 B。HW5確定版は184732/4946 B。第37段階HW5は未計測。

## 逆アセンブリ

[独立16構成の計測表](independent.csv)、[累積計測表](cumulative.csv)、[対象関数の逆アセンブリ比較](disassembly/)を掲載。各構成のELF、リンクマップ、avr-nmとavr-objdumpの全文はローカル計測成果物。実際のFlash差はELFセクションで判定。LTOのローカル番号は比較時に正規化。

02は createFolder 単体が278→254 B。05は新設のNESバス競合ヘルパーが102 Bで、PRG/CHR側の差を相殺。07は外側レジスタ用ヘルパー2本で46 B、readPRGが26 B増・readCHRが8 B減。09はストライドを受けるルーチンが104→114 B、readPRGが6832→6806 B。13の固定ストライド案は全体+28 B。10は応答ヘッダーヘルパー202 Bを追加して全体+64 B、15の限定ヘルパー案も全体+36 B。

最終HW3のFASTCRCカーネル10本と共通終了処理2本の命令列を、移動後のジャンプ先をシンボルで比較し、基準と一致することを確認。PCの2 Mbps送信ループとSD Auto／BootDumpのソースは維持。既存EXEは7e24922c版。

## 検証

最終HW3/HW5の再ビルド成功。SD Auto関連78件合格。PC全回帰328件では基準、最終ともに失敗7、エラー8、スキップ2で対象も一致。設定復元のテスト初期化不足など既存の失敗を含む。SDログ互換・進捗・先読み・パス・書き込みスコープ・融合CRCのホスト試験も合格。実機の速度、NES各マッパー、保存ファイルの独立SHA照合は未実施。計測はローカルで実施。実機書き込みは未実施。

## ローカルで生成したHEXのハッシュ

- hw3 : final/hw3/build/Cart_Reader.ino.hex  SHA-256 D76E41D43FB295935BC3CE862DA9DDAC0335BDF1CFC6330B0BA34CD23E0F9D34
- hw5 : final/hw5/build/Cart_Reader.ino.hex  SHA-256 2985E1903CA57CB2E9D5BF0F2A7DF1ACB9FFFCD9A61F6D6CC1E60422DEE39F36


