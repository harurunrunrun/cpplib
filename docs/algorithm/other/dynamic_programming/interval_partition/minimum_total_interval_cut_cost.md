---
title: Minimum Total Interval Cut Cost (区間切断の最小総費用) [BRKSTRNG]
documentation_of: ../../../../../src/algorithm/other/dynamic_programming/interval_partition/minimum_total_interval_cut_cost.hpp
---

一次元の区間を指定した位置ですべて切断するときの、最小の総費用を返す。
各操作の費用は、その操作で切断する部分区間の長さである。Hu–Tucker 法で計算する。

## API

```cpp
long long minimum_total_interval_cut_cost(
    long long interval_length, const std::vector<long long>& cut_positions
);
```

- `interval_length`: 元の区間 $[0, L]$ の長さ $L$。
- `cut_positions`: 実行するすべての切断位置を狭義単調増加に並べた列。
- 戻り値: すべての切断を実行する順序を選んだときの、費用の合計の最小値。

## 計算方法

すべての切断を終えた後の $M+1$ 個の小区間を、左から順に重み付きの葉とする。
葉の重み $w_i$ は小区間の長さである。切断の過程を二分木で表すと、葉 $i$ は
深さ $d_i$ と同じ回数だけ切断費用に寄与する。したがって総費用は $\sum_i w_i d_i$ となり、
葉の順序を固定した最適二分木の問題に帰着する。

Hu–Tucker 法の第 1 段階では、間に未結合の葉を含まない 2 節点のうち、
重みの和が最小の組を選び、その和を重みとする内部節点に置き換える。
このときの結合費用の合計が最小総費用に一致する。切断順序は返さないため、木の復元は省略する。

未結合の葉を双方向リストで管理し、隣り合う葉の間にある内部節点を左偏ヒープに格納する。
各範囲の候補は、両端の葉と、ヒープ内で重みの小さい順に取り出した内部節点 2 個の計 4 個以下である。
各範囲の最小結合費用を優先度付きキューで管理し、結合によって変化した範囲だけを更新する。

## API別の時間計算量・空間計算量

$M$ を `cut_positions.size()` とする。

| API | 時間計算量 | 空間計算量 |
| --- | --- | --- |
| `minimum_total_interval_cut_cost` | $O(M \log M)$ | $O(M)$ |

## 注意点

- `interval_length > 0` が必要である。
- 各切断位置は $(0, L)$ 内で、重複なく狭義単調増加に並んでいなければならない。
- 前提違反時は `std::runtime_error` を送出する。
- 切断位置が空なら $0$ を返す。
- 最小総費用が `long long` の上限を超える場合は `std::overflow_error` を送出する。
