# 次の容量削減を1回の依頼で始める

[次回用レポート](next-round.md) を開き、「チャットに渡す依頼」とこのレポートのURLを渡してください。GitHubを読めないチャットにはMarkdownファイルを添付できます。ソースの自動抽出はPythonの標準ライブラリで動き、有料のモデルやAPIキーを使いません。GitHubへの書き込みには、リポジトリにpushできる環境が必要です。読み取り専用のチャットには、各案を独立して適用できるパッチとブランチ名で返すよう頼めます。

## レポートの使い方

- 最初にプロファイル、実測Flash・静的RAM、作業ブランチの先端とレポートのファームツリーを照合します。Git上のレポート確定コミットと、実際にコンパイルしたコミットではSHAが異なることがあります。ファームの内容は `git rev-parse <確定SHA>:Cart_Reader` で照合できます。
- 同じ変数の値別分岐、違う引数で繰り返す呼び出し、複数関数に現れる呼び出しの組を比較します。リンク先は測定時のソースです。関数名の紐付けは逆アセンブルに基づくヒューリスティックで、同名関数・オーバーロード・条件コンパイルはソースとビルド設定で確認してください。
- 各箇所に直近の関連台帳エントリを最大2件添えます。過去に失敗した関数も対象にします。単独と累積時の差分はFlash・静的RAMの順で、0と未計測を区別します。新しい実装でどの命令やデータが消えるかを説明できる箇所から検討します。
- レポートの15件は調査の入口です。上位にあることは削減量や採用の保証を意味しません。特に通信・GPIO・メモリアクセスの順序とタイミングを保ち、機械語の完全一致が見つからない箇所も調べてください。

## その場で最新の資料を作る

自動公開より先に手元で使う場合も同じ生成器が使えます。Git・Python 3・GitHub CLIを用意し、Actionsのアーティファクトを読み取れるGitHubアカウントで `gh auth login` 済みの状態で実行します。書き込み用トークンやモデルAPIキーは不要です。

```sh
git clone --branch experiment/size-reduction-phase2 https://github.com/fakkuyuu/cartreaderPC.git cartreader
git -C cartreader fetch origin experiment/size-next-round-brief
git -C cartreader show FETCH_HEAD:.github/scripts/size-next-round.py > size-next-round.py
python size-next-round.py --from-github --repo cartreader --out next-round.md
```

作業ブランチ先端に含まれる最後の統合記録を選び、そのファームと同じソースであることを照合してから出力します。進行中の計測がある場合、直近の確定版の資料になります。古いRunのアーティファクトの保存期間が過ぎた場合も、すでに公開済みのMarkdownはGitに残ります。

## 過去の回を再現する

GitHub Actionsの `auto-integration-<attempt>` アーティファクトを展開し、次のコマンドを実行します。例の `repo` は測定対象の `Cart_Reader` と同じツリーの、変更のないGitチェックアウトです。過去のSHAがローカルにない場合は先にfetchします。台帳は結果ブランチのJSONを使います。

```sh
git fetch origin experiment/size-measurement-results
git show FETCH_HEAD:size-measurements/candidate-ledger.json > ledger.json
python .github/scripts/size-next-round.py --repo repo --artifact extracted --ledger ledger.json --out next-round.md
```

`--prefix auto-base` を指定すると、その回の開始時点のファームを調べます。その回の採否・サイズ差分と後続Runを台帳から除くため、過去の成功案を事前に発見できたかを試せます。第119回の開始版 `0acb4fde` とRun `46622764737` では最初の項目がNESの `setMapper` になり、その後の実測では同関数の編集・描画の変更でFlashが150 B減りました。

通常の自動統合では、最終ビルドの出力から同じレポートを作り、CI通過後に `size-auto-results/next-round.md` が確定版と一緒に公開されます。補助解析を作れなかった場合はその回のソースとRunを示す案内に切り替えます。
