---
title: 0/1 Knapsack Maximum Value with Minimum Cost (0/1ナップサックの最大価値・最小費用) [PARTY]
documentation_of: ../../../../../src/algorithm/other/dynamic_programming/resource/knapsack_max_value_min_cost.hpp
---

合計コストが `capacity` 以下という条件で合計価値を最大化し、その最大値を達成する最小の合計コストもあわせて返す 0/1 ナップサック。候補のコストを公約数で縮約し、幅の小さい方の軸（コストまたは価値）で動的計画法を行う。

## API

```cpp
struct KnapsackItem { int cost, value; };
struct KnapsackOptimum { int minimum_cost, maximum_value; };
KnapsackOptimum knapsack_max_value_min_cost(int capacity, const std::vector<KnapsackItem>& items);
```

- `KnapsackItem::cost`: 品物を選んだときに消費するコスト。
- `KnapsackItem::value`: 品物を選んだときに得る価値。
- `KnapsackOptimum::maximum_value`: 合計コスト `capacity` 以下で得られる合計価値の最大値。
- `KnapsackOptimum::minimum_cost`: `maximum_value` を達成する合計コストの最小値。
- `knapsack_max_value_min_cost`: 各品物を高々 1 回選ぶときの上記の最適値を返す。

## API別の時間計算量・空間計算量

$N$ を品物の個数、$C$ を容量、$G$ を利用できる正のコストの最大公約数、$V$ をその品物の価値の総和とする。すべての有益な品物が収まる場合は $O(N)$ 時間、$O(1)$ 追加領域で求める。それ以外では $D=\min(\lfloor C/G\rfloor,V)$ とする。

| API | 時間計算量 | 空間計算量 |
| --- | --- | --- |
| `knapsack_max_value_min_cost` | $O(N(1+D))$ | $O(1+D)$ |

## 注意点

- `capacity` と各品物の `cost`, `value` は非負でなければならない。
- 条件に違反した場合は `std::runtime_error` を送出する。
- 最適値が `int` の範囲を超える場合は `std::overflow_error` を送出する。
