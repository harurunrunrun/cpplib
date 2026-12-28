---
title: Nondecreasing Digit-Sum Partitions (桁和非減少分割の個数) [ANARC05H]
documentation_of: ../../../../src/algorithm/string/sequence/count_nondecreasing_digit_sum_partitions.hpp
---

数字列を、各部分の桁和が左から非減少になるように分割する方法の数を返す。

## count_nondecreasing_digit_sum_partitions

```cpp
unsigned long long count_nondecreasing_digit_sum_partitions(const string& digits);
```

空でない連続部分列へのすべての分割を数える。空文字列では 1 を返す。

## 時間計算量・空間計算量

$N$ を `digits` の長さとする。

| API | 時間計算量 | 空間計算量 |
| --- | --- | --- |
| `count_nondecreasing_digit_sum_partitions` | $O(N^2)$ | $O(N^2)$ |

末尾の区間が $[i,j)$ である分割の個数を `dp[j][i]` に保存する。
区切り位置 $j$ を固定して次の区間 $[j,k)$ を右に延ばすと、桁和は減少しない。
したがって、直前の区間の桁和が次の区間の桁和以下になる始点 $i$ は、
$j-1$ から左へ順に追加できる。各始点の個数を一度ずつ加算するため、
区切り位置ごとに $O(N)$ 時間で遷移できる。
DP 表の要素数は $N(N+1)/2$ 個で、各要素は 128 ビット整数である。

## 注意点

- 数字以外を含む場合は `std::runtime_error` を送出する。
- 最終的な答えが `unsigned long long` の範囲を超える場合は `std::overflow_error` を送出する。
- 桁和を `int` で表せない長さの入力では `std::length_error` を送出する。
