---
title: Connected Component Value Sums (連結成分頂点値和) [IAPCR2F]
documentation_of: ../../../../../src/algorithm/graph/connectivity/components/connected_component_value_sums.hpp
---

無向グラフの各連結成分について、属する頂点の値の総和を求める。

## connected_component_value_sums

```cpp
vector<long long> connected_component_value_sums(
    const vector<long long>& values,
    const vector<pair<int, int>>& edges
)
```

## 引数

- `values[v]`: 頂点 `v` の値。頂点数 $N$ は `values.size()` である。
- `edges`: 0-indexed の端点を持つ無向辺の列。

## 戻り値

各連結成分の頂点値の総和を、昇順に並べて返す（孤立頂点も 1 つの成分として数える）。

## 計算方法

Union-Find で成分数を管理する。成分が 1 つになった後も残りの辺の端点は検査する。全ての頂点が孤立している場合は頂点値のコピーを使い、連結な場合は 1 つの変数に集計する。

それ以外の場合は、併合を終えた根のサイズ欄を出力先の番号に再利用し、成分数と同じ長さの配列に頂点番号順で加算する。結果が既に昇順ならソートを省く。

## API別の時間計算量・空間計算量

頂点数を $N$、辺数を $M$、成分数を $K$、逆アッカーマン関数を $\alpha$ とする。

| API | 時間計算量 | 空間計算量 |
| --- | --- | --- |
| `connected_component_value_sums` | $O((N + M) \alpha(N) + K \log (K + 1))$ | $O(N)$ |

## 注意点

- 辺の端点は $[0, N)$ でなければならず、違反時は `std::out_of_range` を送出する。
- 頂点番号順に加算した途中の和または最終的な成分和が `long long` の範囲を超える場合は `std::overflow_error` を送出する。
- `values.size()` が `int` の最大値を超える場合は `std::length_error` を送出する。
- 自己ループと多重辺を許す。
