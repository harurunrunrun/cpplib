---
title: Weighted Grid Shortest Path (重み付き格子最短路) [BYTESE1]
documentation_of: ../../../../../src/algorithm/graph/shortest_path/specialized/weighted_grid_shortest_path.hpp
---

非負の頂点コストをもつ長方形の格子上で、4 近傍の移動による最短路のコストを Dijkstra 法で求める。

## `weighted_grid_shortest_path`

```cpp
long long weighted_grid_shortest_path(
    const std::vector<std::vector<long long>>& cost,
    int start_row,
    int start_column,
    int target_row,
    int target_column
);
```

## 引数

- `cost`: 各マスに入るときに加算する非負のコスト。
- `start_row`, `start_column`: 始点のマス（0-indexed）。
- `target_row`, `target_column`: 目標のマス（0-indexed）。

## 戻り値

始点から目標まで 4 近傍で移動する最小コスト。始点と目標を含め、通る各マスの `cost` を 1 回ずつ加算する。

どの隣接マスから入っても、加算されるのは移動先のマスのコストである。Dijkstra 法で最初に取り出された隣接マスが最小の確定距離を持つため、移動先の最短距離は初めて発見した時点で決まる。同じマスを再びキューに入れる必要はなく、目標を発見した時点で終了できる。

## 計算量

マスの個数を $V$ とする。

| API | 時間計算量 | 空間計算量 |
| --- | --- | --- |
| `weighted_grid_shortest_path` | $O(V\log(V + 1))$ | $O(V)$ |

## 注意点

- `cost` が空、先頭行が空、行の長さが不揃い、または負のコストを含む場合は `invalid_argument` を送出する。
- 始点または目標が格子外なら `out_of_range` を送出する。
- 行数・列数が `int` に収まらない場合や、マスの個数が `std::size_t` に収まらない場合は `length_error` を送出する。
- 加算前に上限を検査し、範囲外になる経路は探索しない。コストは非負なので、その先で表現可能な範囲に戻ることはない。最短距離が `long long` に収まらない場合は `overflow_error` を送出する。
