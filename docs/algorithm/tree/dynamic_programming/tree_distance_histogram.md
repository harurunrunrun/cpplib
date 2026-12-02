---
title: Weighted Tree Distance Histogram (頂点重み付き木の距離分布) [frequency_table_of_tree_distance]
documentation_of: ../../../../src/algorithm/tree/dynamic_programming/tree_distance_histogram.hpp
---

木の頂点対を距離ごとに数える。

木の隣接辺を頂点順の連続領域に置く。点対数のヒストグラムでは木が鎖なら距離ごとの個数を直接求める。星形では根と葉の組、葉同士の組をそれぞれ線形時間で集計する。

## API

```cpp
std::vector<long long> tree_distance_histogram(int n, const std::vector<std::pair<int, int>>& edges)
template<int MOD>
std::vector<Modint<MOD>> tree_distance_pair_sums(
    const std::vector<Modint<MOD>>& mass, const std::vector<std::pair<int, int>>& edges)
```

- `tree_distance_histogram(n, edges)` は、長さ $n$ の列を返し、添字 $d$ に距離がちょうど $d$ である相異なる頂点の非順序対の個数を格納する。添字 $0$ の値は $0$ である。辺は `(u, v)` で与える無向木で、距離は辺数で測る。
- `tree_distance_pair_sums<MOD>(mass, edges)` は、各頂点対の寄与を $1$ ではなく `mass[u] * mass[v]` にしたものを、法 `MOD` で返す。

重心分解の各段で、枝を深さの小さい順に処理する。すでに処理した枝との畳み込みで、重心を通る頂点対を一度ずつ数える。`tree_distance_histogram` は各積の係数に応じて必要な法を選び、CRT で個数を復元する。64 ビット畳み込みの入力上限を超える頂点数では、法 $998244353$ と $469762049$ の距離分布を使う。

## 時間計算量

$O(N\log^2 N)$ 時間、$O(N)$ 空間である。

## 注意点

- 木でない入力では `std::invalid_argument`、頂点が範囲外の場合は `std::out_of_range` を送出する。`n < 0` の場合も `std::invalid_argument` を送出する。
- `MOD` は $2$ 以外の素数で、畳み込みに必要な長さの NTT が使えなければならない。
- 二法で距離分布を復元する場合、各距離の個数は $998244353 \times 469762049$ 未満でなければならない。
- 空木と 1 頂点の木も許す。
