---
title: Irreducible Pairs from Distance Matrix (距離行列の既約な頂点対) [ROADNET]
documentation_of: ../../../../../src/algorithm/graph/specialized/metric_analysis/irreducible_pairs_from_distance_matrix.hpp
---

有限距離空間の距離行列から、第三の頂点を経由する等長な分解を持たない頂点対を列挙する。

## `irreducible_pairs_from_distance_matrix`

```cpp
vector<pair<int, int>> irreducible_pairs_from_distance_matrix(
    const vector<vector<long long>>& distances
);
```

番号の小さい頂点を $i$、大きい頂点を $j$ とする。どの第三の頂点 $k$ に対しても $D_{ij} \ne D_{ik} + D_{kj}$ となる組だけを辞書順で返す。ここで $D$ は `distances` を表す。
異なる頂点間の距離がすべて正なら、これらの組を重み $D_{ij}$ の無向辺とすると、入力の距離を保つために直接残す必要がある辺の集合が得られる。

## API別の時間計算量・空間計算量

頂点数を $N$、戻り値の組数を $K$ とする。

| API | 時間計算量 | 空間計算量 |
| --- | --- | --- |
| `irreducible_pairs_from_distance_matrix` | $O(N^3)$ | $O(K)$ |

## 注意点

- 行列は正方、非負、対称、対角成分 $0$ で、三角不等式を満たさなければならない。
- 頂点数は `int` に収まる必要がある。
- 構造・非負性・対称性・三角不等式の違反には `invalid_argument`、頂点数が大きすぎる場合には `length_error` を送出する。
- 対称性の検査後は $D_{kj}=D_{jk}$ を利用し、2 行を同じ列順で走査する。等長の経路を見つけた後も、より短い経路による三角不等式の違反がないか検査する。
- 各距離は非負の `long long` なので、加算前に `unsigned long long` に変換すれば 2 項の和を正確に表せる。
