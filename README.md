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

### ライブラリ横断検索

トップページや `search.html` から「ライブラリ横断検索」（`cross-search.html`）を開く。
リポジトリ名、概要、C++ ファイルのパスを検索できる。たとえば「セグメント木」と
`segment_tree` は同じ結果になり、`atcoder DSU` のように作者名と併用できる。
ライセンスを複数選ぶと、いずれかに該当するリポジトリを表示する。「不明」は利用許可を意味しない。
ファイル名から収録時のコミット、リポジトリ名から GitHub のトップ、ライセンス名から確認できた利用条件を開ける。

検索データは静的ファイルとして配布し、閲覧時や文書ビルド時に GitHub API は使用しない。
コード本文は収録しない。更新する場合は以下の手順で行う。

1. `.competitive-verifier/docs/static/assets/js/cross-library-catalog.js` の各項目の
   `repo` と `rev`（コミット SHA）を指定し、その版の `license` と `terms`（条件の記載箇所）を確認する。
   必要に応じて `root` に検索対象のディレクトリを末尾の `/` 付きで指定する。
2. 認証済みの GitHub CLI がある環境で `python3 scripts/update_cross_library_paths.py` を実行する。
   新規・変更分のみ取得する。除外規則を変更した場合は `--all` を付けて全件を再取得する。
3. `node scripts/test_cross_search.js` で検索・絞り込み・リンクを検査し、
   生成された `cross-library-paths.js` も一緒にコミットする。

## Test layout

- `test/onlinejudge/*.test.cpp`: online judgeを使うverification
- `test/standalone/*.test.cpp`: 自己完結する独自テスト
- `test/generator/<name>/`: 独自テストケースのgenerator
- `test/checker/<name>/`: 独自checker
- `test/tools/`: verification用の補助ツール

独自テストは `competitive-verifier: STANDALONE` を指定し、`make verify` から実行する。generatorとcheckerもテスト資産として残し、テスト本体と一緒にコミットする。
