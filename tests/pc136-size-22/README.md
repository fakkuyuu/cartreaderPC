# PC136 第22回　ファイル初期化の共通化と関数別のコンパイラ設定

2026年12月24日、`experiment/pc136-size-22` で検証しました。対象はV15.5-PC136、対応するPCアプリはPC136です。第21回 [b03ddce4](https://github.com/fakkuyuu/cartreaderPC/commit/b03ddce48c1b41924f40e32a77185c1e1ee2c379) の変更を引き継ぎ、ファーム [16a7ef29](https://github.com/fakkuyuu/cartreaderPC/commit/16a7ef29365aa6cd35018ed14bfac417172af46f)、比較ビルド [6d7c404f](https://github.com/fakkuyuu/cartreaderPC/commit/6d7c404f6958d25893199f78483c05c64ef0d61d)、Windows配布試験 [dfa32f9b](https://github.com/fakkuyuu/cartreaderPC/commit/dfa32f9b2247040515c17c158cd5a4517e5ddc7e) の順で確認しました。Config.h、IDE全体のコンパイラ設定、PCアプリ、ブートローダーは変更していません。

## 容量

[計測した101構成](measurements.json) はすべてFlash使用量が減り、静的RAMはすべて同じでした。最小の削減量はLYNX単独とNGP単独の94 B、中央値は758 B、最大はHW3・14機種＋Flash書き込みの1,556 Bです。このHW3構成では現行ローダーの上限245,760 Bまで6,802 B、256 B単位で切り上げても6,656 Bの余裕があります。

単位はBです。初期化のみ、関数別設定のみは、それぞれ第21回に片方だけを適用した結果です。差分は両方を適用した第22回と第21回の比較です。

| 基板 | 機種数 | Flash書込 | 第21回 | 初期化のみ | 関数別設定のみ | 第22回 | 差分 | 静的RAM |
|---|---:|---|---:|---:|---:|---:|---:|---:|
| HW3 | 6 | 無効 | 177,066 | 176,022 | 176,788 | 175,758 | -1,308 | 4,480 |
| HW3 | 6 | 有効 | 204,638 | 203,598 | 204,176 | 203,142 | -1,496 | 4,676 |
| HW3 | 14 | 無効 | 207,436 | 206,556 | 206,936 | 206,068 | -1,368 | 4,655 |
| HW3 | 14 | 有効 | 240,514 | 239,630 | 239,830 | 238,958 | -1,556 | 4,852 |
| HW5 | 6 | 無効 | 176,368 | 175,308 | 176,130 | 175,080 | -1,288 | 4,858 |
| HW5 | 6 | 有効 | 204,204 | 203,150 | 203,782 | 202,738 | -1,466 | 5,054 |
| HW5 | 14 | 無効 | 204,098 | 203,200 | 203,634 | 202,742 | -1,356 | 5,035 |
| HW5 | 14 | 有効 | 237,186 | 236,286 | 236,534 | 235,644 | -1,542 | 5,230 |

標準6機種はGBX・MD・N64・NES・SMS・SNESです。14機種ではMSX・NGP・PCE・SFM・ST・SV・VBOY・WSを追加しています。

## 変更内容

[PcStorage.h](../../Cart_Reader/PcStorage.h) で、ATmega2560用に `HybridFsFile` の初期化を1つの関数にまとめました。PC用とSD用のファイルは各インスタンスに残し、元のメンバー初期化を維持しています。主要8構成のいずれでも、生成された122 Bの関数を7か所から呼びます。ファイルオブジェクトを作る際に関数呼び出しが入ります。データブロックごとにこの関数を呼ぶ処理は追加していません。

[事前調査](https://github.com/fakkuyuu/cartreaderPC/actions/runs/51570301373) では [13d8b2ca](https://github.com/fakkuyuu/cartreaderPC/commit/13d8b2ca0de17f5ff9551d78c408bbc25e0ac4e4) のHW3・14機種＋Flash書き込みで、23関数に現行設定を含む20通りの設定を試しました。23関数に一律で適用した場合、`no-split-wide-types` は494 B減、`no-ivopts` は386 B増でした。個別に見るとGBAの書き込み関数には後者が有効です。[CompactLoops.h](../../Cart_Reader/CompactLoops.h) では13関数に絞り、対象機種とFlash書き込みの有効・無効に応じて関数宣言に設定を付けています。対象はATmega2560、AVR GCC 15.2、HW3またはHW5、PCメニュー、PCとSD両対応、SPI_DRIVER_SELECT=3の組み合わせです。

[事前調査データ](survey.json) と [主要8構成の逆アセンブル集計](function-counts.json) の各関数の配列は順に、関数サイズ、Y相対のLDD命令数、Y相対のSTD命令数を表します。HW3・14機種＋Flash書き込みでN64のコントローラーメニューは1,830 Bから1,468 Bに減少し、この2命令の合計は159から12に減りました。移動した初期化処理の命令は共通関数側にあります。命令数はプログラム内の静的な個数で、実行回数やスタック使用量は別途計測が必要です。

## 検証

- [計測と回帰テスト](https://github.com/fakkuyuu/cartreaderPC/actions/runs/51571351970) で主要8構成をそれぞれ4通りビルドし、第21回のイメージをSHA-256まで照合しました。他の93構成は第22回をビルドして第21回の保存値と比較しました。過去の候補台帳の事前照合を通過しました。過去の差分を復元できない記録が1件あります。
- 主要8構成でPC転送関連24関数と補助11関数、HW3でSD高速処理12個または18個について、アドレスなどを正規化して命令列を比較しました。NESのPRG読み出しの代表10ケースで、各構成の呼び出し順と引数が一致しました。
- Flash書き込み有効の4構成で、N64・GBA・MD・NESの変更対象の書き込み関数が呼ぶ関数を逆アセンブル上で照合し、NESの2つの待ちループも確認しました。実機での読み書き、バスのタイミング、処理速度、最大スタック使用量は未確認です。
- [ファイルの初期化試験](offline/handles.cpp) では、PC136の実際のクラス宣言とArduino・SdFatのスタブを使いました。3個を同時に保持し、破棄後に同じ領域を再利用して、初期状態、状態の独立性、破棄回数をホスト上で確認しました。

同じ計測の `summary-1` と `measurements-0-attempt-1` から `measurements-7-attempt-1` までを同じフォルダーに展開すると、次の手順でHEX、ELF、書き込みイメージ、静的RAM、呼び出し先を再確認できます。個別の計測ファイルは7日間保存されます。リポジトリ直下から実行してください。

```sh
d=tests/pc136-size-22/offline
python3 -B "$d/verify.py" 展開先
for flag in '' -D__AVR_ATmega2560__
do
  g++ -std=gnu++11 -Wall -Werror -Os -flto -I"$d/stubs" -ICart_Reader $flag "$d/handles.cpp" -o /tmp/pc136-handles && /tmp/pc136-handles
done
```

## 配布試験

[第19回の自動計測方式](../../Cart_Reader/data/PC136/README.md) を維持し、第18回で選択した設定を使って101構成を第22回で再計測しました。[既知のイメージ一覧](../../Cart_Reader/data/PC136/Known.cs) を更新しています。未登録時は第22回の共通変更を適用した上で3設定を比較します。未計測の機種の組み合わせで同じ効果が出る保証はありません。

### Windowsでの再現確認

[付属IDEの動作試験とZIP作成](https://github.com/fakkuyuu/cartreaderPC/actions/runs/51572504327) は14ジョブ成功。主要8構成とWSV・CPS3単独は追加の比較ビルドなしでサイズとイメージが一致しました。未登録の2構成は初回、キャッシュ再利用時とも選択結果とリンク後のイメージが一致しました。HW3では途中で14機種に戻してから13機種を再度ビルドしています。

| 未登録構成 | 従来 | 関数を限定 | 広く適用 | 採用差分 | 静的RAM | 初回 | 保存済み |
|---|---:|---:|---:|---:|---:|---:|---:|
| HW3・14機種からWSを除外、Flash有効 | 231416 | 231150 | 231228 | -266 | 4810 | 133.6秒 | 45.4秒 |
| HW5・6機種にWSを追加、Flash無効 | 182542 | 182330 | 182318 | -224 | 4905 | 121.6秒 | 19.2秒 |

単位はBです。時間はWindowsランナーでの各1回分で、起動・設定・最終ビルドも含みます。[検証ログ抜粋](windows.json) の R19 は引き継いだ計測ツール名で、検証対象は第22回です。[PC側の回帰テスト](https://github.com/fakkuyuu/cartreaderPC/actions/runs/51572504324) は348件中346件成功、2件スキップでした。

### 配布試験用ZIP

GitHub Actionsでの保存期間は30日です。外側のZIPを展開し、中のZIPも展開して使います。ソースZIPは全124ファイルを配布試験コミットと照合しました。60ファイルは改行形式だけが異なり、Config.hは完全に一致しました。以下は外側のZIPのSHA-256です。

- [PC136-R22-Portable-Windows](https://github.com/fakkuyuu/cartreaderPC/actions/runs/51572504327/artifacts/17760804941) `6d61525e8ecba064ae493eac1766163ab5f080aa23b66eac0181daec7c7f5918`
- [PC136-R22-Sketch](https://github.com/fakkuyuu/cartreaderPC/actions/runs/51572504327/artifacts/17761114440) `e103249f0f0dde0358975b5e40fc0262c203c2b3c4d11b9ad288f11977e11efd`
