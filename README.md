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

トップページと各カテゴリの「ライブラリ検索」から専用ページ（`search.html`）を開く。
用途、日英の名称、C++ の識別子、問題 ID で全カテゴリを横断検索できる。
入力中に結果が更新され、Enter または「検索」で同じページ内で検索を実行する。
入力に近い名前が「もしかして？」に表示された場合は、候補を選んで再検索できる。
スクロールすると続きが表示され、結果のリンクを選ぶと文書が開く。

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
