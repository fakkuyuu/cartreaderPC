# PC137 Portable IDE automatic size optimization

The bundled IDE is already set up. Select your hardware and systems in `Config.h` and build as usual. An uncached configuration may run up to three trial builds before the final build. Trials do not write to the reader. The helper retains its internal PC136 file names for compatibility.

## PC137付属IDEの自動計測

配布ZIPは設定済みです。IDEを起動し、`Config.h` で基板と機種を選び、通常どおり検証してください。比較中は本体への書き込みを行いません。互換性のため補助ツールのファイル名と内部設定名にはPC136が残ります。

### 14機種でFlashプログラマーも使う場合

カートリッジ書き込み用の `ENABLE_FLASH` と、プログラマー用の `ENABLE_FLASH8`、`ENABLE_FLASH16` は別設定です。両方の幅を使う場合は3つとも有効にします。補助ツールはHW3で245,760 Bを安全側の上限として扱います。

## 従来のPC136付属IDEにソースだけ入れる場合

1. IDEを終了し、以前の `Cart_Reader` と個人の設定をスケッチブックの外に退避します。
2. この版の `Cart_Reader` フォルダー全体を `Arduino IDE/portable/sketchbook/` に入れ、設定を反映します。
3. `Cart_Reader/data/PC136/Setup.cmd` を一度ダブルクリックしてからIDEを起動します。

この処理はWindowsの.NET Framework付属のC#コンパイラで補助EXEを作成します。対象は未変更のPC136ポータブル版です。管理者権限は不要です。対象のAVRフォルダーに `PC136Local.exe` を設置し、`platform.local.txt` をバックアップしてビルド処理を追加します。独自の設定があれば上書きを中止します。インストールしていない従来のIDEでは対応環境での第18回の事前設定、関数別の設定、表示文字列の圧縮が有効になります。未登録構成の自動計測にはセットアップが必要です。補助ツールのソースを更新した場合はセットアップを再実行してください。

## 選択方法

- 対象はHW3・HW5のPCメニューとPC/SD両対応構成です。追加の最適化にはATmega2560、AVR GCC 15.2、SPI_DRIVER_SELECT=3が必要です。
- 上の条件で、GBX、N64、NES、SMS、MD、MSX、SNESのうち4つ以上を有効にすると、一部の表示文字列をコンパイル時に圧縮します。3つ以下では従来の形式を使います。どちらも追加の操作は不要です。
- ソース、設定、ツール一式が第34回で再ビルドした101構成のいずれかと一致すると、その結果を使います。機種ごとの最適化設定は第18回の選択を引き継ぎます。改行形式の差は許容します。コメントの変更などでも再計測になることがあります。
- 未登録時は第17回相当、対象関数を絞った設定、広い範囲に適用する設定を順に試します。静的RAM増加と容量超過を除外し、Flashが最小の設定を選びます。従来設定と同じなら従来設定を優先します。すべてのコンパイラ設定を探索する機能ではありません。
- 初回は最大3回の試験ビルドとIDEの最終ビルドを行います。比較結果は `%LOCALAPPDATA%\CartReaderPC\R19` に構成別に保存します。再計測する場合はIDEを終了してこのフォルダーを退避してください。結果を外部に送信する処理はありません。
- 試験ビルド失敗時は第18回の判定に戻します。最終ビルドのFlash・静的RAM・書き込みデータが予想と異なる場合は書き込みを止めます。再検証しても異常が続くときは設定やツールの差を確認してください。HW3では256バイト単位で245,760 B、HW5では253,952 Bを上限とします。
- IDEのビルド出力で `PC137 known`、`measured`、`cached`、`fallback` を確認できます。各ビルド先の `pc136-local/report.txt` にも判定と最終サイズを記録します。

## 一時停止と解除

このREADMEと同じフォルダーに空の `disable.txt` を置くとローカル比較だけを停止します。再開時はそのファイルを取り除きます。IDEへの組み込みを解除する場合はIDEを閉じ、このフォルダーのコマンドプロンプトで `Setup.cmd --restore` を実行します。設定が導入後に変わっていれば復元を中止します。
