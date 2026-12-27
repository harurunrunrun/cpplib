---
title: Tree Distance Sums (木の全頂点距離和) [ABC220_F]
documentation_of: ../../../../src/algorithm/tree/dynamic_programming/tree_distance_sums.hpp
---

無向木の各頂点について、全頂点への距離の総和を返す。

## API

```cpp
std::vector<long long> tree_distance_sums(
    int n,
    const std::vector<std::pair<int, int>>& edges
)
```

戻り値の `v` 番目は、頂点 `v` から全頂点への距離（辺数）の総和である。
`n == 0` では空の `std::vector` を返す。
頂点 0 を根とし、それ以外の葉を順に取り除いて部分木の頂点数を集計する。
各頂点について、残っている隣接頂点の番号の排他的論理和と次数を管理すると、次数が 1 になった時点で親が分かる。
根からの距離和は、根以外の各頂点の部分木サイズの総和に等しい。
葉を取り除いた逆順に親から子に根を移すと、子の部分木の $s$ 頂点への距離が 1 減り、残りは 1 増えるため、距離和の変化は $n-2s$ である。

## API 別の時間計算量・空間計算量

$N = n$ とする。

| API | 時間計算量 | 空間計算量 |
| --- | --- | --- |
| `tree_distance_sums(n, edges)` | $O(N)$ | $O(N)$ |

## 注意点

- $n$ は非負でなければならない。
- 頂点番号は $[0, n)$ である。
- `n > 0` では、`edges` は $n-1$ 本の辺からなる連結な無向木でなければならない。
- `n == 0` では `edges` も空でなければならない。
- 頂点の範囲、辺数、連結性、非巡回性の違反では `std::runtime_error` を送出する。
- 距離の総和は `long long` に格納する。
