---
title: KLL Sketch (KLLスケッチ)
documentation_of: ../../../src/approximate/streaming/kll_sketch.hpp
---

各レベルに最大 $K$ 個の値を置き、満杯になったレベルをソートして偶数番目または奇数番目をランダムに選んで次のレベルへ昇格させる、容量固定の分位点スケッチである。レベル $\ell$ の値は重み $2^\ell$ を持つ。

## 使い方

~~~cpp
KLLSketch<int> sketch(128, 24, 123); // レベルごとの容量、レベル数の上限、シード
sketch.add(42);
auto median = sketch.quantile(0.5L);

KLLSketch<int, 128> fixed(123);      // 容量をテンプレート引数で固定する版（レベル数 32）
~~~

`KLLSketch<T, K, MaxLevels, Compare = std::less<T>>` の `K` を省略すると、容量 $K$（デフォルト 200）とレベル数の上限 $L$（デフォルト 32）を実行時に指定して `std::vector` に保存する可変長版になる。`K` を指定すると `std::array` に保存する固定長版になり、`MaxLevels` を省略すれば 32 が使われる。

## API

- `KLLSketch(capacity = 200, maximum_levels = 32, seed = 0, compare = Compare{})`（可変長版）/ `KLLSketch(seed = 0, compare = Compare{})`（固定長版）: 空で構築する。
- `add(value)`: 値を追加し、満杯になったレベルを圧縮する。
- `quantile(probability)`: 保持している値の重み付き順位 $\lfloor p(N-1)\rfloor$（$N$ は追加総数）に当たる値を返す。
- `clear(seed = 0)`: 空に戻し、乱数生成器をシードで初期化し直す。
- `size()`: 追加した値の総数 $N$ を返す。
- `retained_items()`: 保持している値の個数 $R$ を返す。
- `capacity_per_level()`, `maximum_levels()`: $K$, $L$ を返す。
- `typical_rank_error_rate()`: $1/\sqrt{K}$ を返す。

## 分位点の選択

$K \ge 32$ で、`T` が `bool` 以外の整数型、`Compare` が `std::less<T>` の場合、整列済みの上位レベルを再利用する。圧縮では整列した $K/2$ 個を一度に昇格させる。上位レベルは 2 回目の受け取りで満杯になり、直ちに圧縮されるため、追加完了時には空か整列済みである。

レベル 0 だけをコピーして整列する。残った要素が最も多いレベルの中央の値を基準に、各レベルで二分探索し、基準値未満と基準値以下の重みの合計をそれぞれ求める。指定順位が両者の間にあれば基準値を返し、それ以外では該当する側だけを残す。照会によって保持値や乱数生成器の状態は変化しない。

小容量では各レベルを個別に探索する負担を避けるため、従来どおり全保持値をソートする。浮動小数点型や独自の比較関数を使う場合も、比較上同値の要素の選択を維持するため全体をソートする。

## 時間計算量

- コンストラクタ: $O(KL)$、空間計算量 $O(KL)$
- `add`: 償却 $O(\log K)$。1 回の連鎖的な圧縮は最悪 $O(KL\log K)$、追加空間 $O(K)$
- `quantile`（整列済みレベルを利用）: $O(K\log K + L^2\log^2 K)$、追加空間 $O(K+L)$。各反復で少なくとも 1 レベルの候補数が半分以下になり、反復は最大 $O(L\log K)$ 回である。
- `quantile`（全体をソート）: $O(L+R\log R)$、追加空間 $O(R)$（$R\le KL$）
- `clear`, `retained_items`: $O(L)$
- その他: $O(1)$

## 注意点

- 圧縮時の偶奇選択が独立なら、順位の誤差は典型的に $O(N/\sqrt{K})$、相対誤差 $\varepsilon$ を超える確率は $e^{-\Theta(K\varepsilon^2)}$ である。
- `add` で最上位レベルからさらに昇格が必要になる場合は、状態を変更せずに `std::overflow_error` を投げる（強い例外保証）。$N$ が 64 bit を超えた場合も同様。
- 空のスケッチへの `quantile` は `std::logic_error`、`probability` が $[0,1]$ の外なら `std::out_of_range` を投げる。
- $K$ は 2 以上の偶数、$L$ は 1 以上 63 以下でなければならない。固定長版は `static_assert`、可変長版は `std::invalid_argument` で検査する。
