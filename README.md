# cpplib
under construction

## Local verification

WSLまたはLinuxのリポジトリルートで実行する。

```sh
make verify
```

初回実行時に `.competitive-verifier/venv` を作り、competitive-verifierをインストールする。

新規ファイルはcompetitive-verifierが列挙できるよう、実行前に `git add` しておく。

## Local documentation

Ubuntu/WSLでは最初にRubyとBundlerをインストールする。

```sh
sudo apt install ruby-all-dev ruby-bundler
make docs
```

`make docs` はtestを実行せず、HTMLを `.competitive-verifier/site` に生成する。直前の `make verify` の結果があれば、検証状況もHTMLへ反映する。ブラウザで `.competitive-verifier/site/index.html` を開けば確認できる。

ローカルサーバーで確認する場合は次を実行し、<http://127.0.0.1:4000>を開く。

```sh
make docs-serve
```

Jekyll sourceのみ生成する場合は `make docs-source` を実行する。

### ライブラリ検索

トップページと各カテゴリの検索欄から、全カテゴリのライブラリを横断検索できる。
「区間で k 番目に小さい値」「グループの合併を取り消したい」などの用途のほか、
英語名、C++ の識別子、問題 ID（例 `GRL_1_A`）も指定できる。

`make docs-source` と GitHub Pages のビルド時に、公開対象のヘッダーに対応する
日英のタイトル、概要、API 名と `scripts/docs_search_aliases.json` の別名から検索データを生成する。
初回の検索時にデータを読み込み、各文書を概念とする明示的意味解析（ESA）と
TF-IDF の類似度、名前の一致を組み合わせてブラウザ内で順位を決める。
検索語の外部送信やモデルのダウンロードは行わない。

Node.js がある環境では、`python3 scripts/test_reorder_competitive_verifier_index.py`
で実際の文書を使った検索順位も検査する。

## Test layout

- `test/onlinejudge/*.test.cpp`: online judgeを使うverification
- `test/standalone/*.test.cpp`: 自己完結する独自テスト
- `test/generator/<name>/`: 独自テストケースのgenerator
- `test/checker/<name>/`: 独自checker
- `test/tools/`: verification用の補助ツール

独自テストは `competitive-verifier: STANDALONE` を指定し、`make verify` から実行する。generatorとcheckerもテスト資産として残し、テスト本体と一緒にコミットする。
