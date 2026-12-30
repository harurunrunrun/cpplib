---
title: Longest Decreasing Subsequence with Pivot Reset (基準位置で条件を一度解除できる最長減少部分列) [BAT3]
documentation_of: ../../../../src/algorithm/other/sequence/longest_decreasing_subsequence_with_pivot_reset.hpp
---

列の狭義減少部分列について、指定位置の要素を選んだ場合に限り、その次に選ぶ 1 要素だけ大小条件を解除できるときの最大長を返す。指定位置を使わない通常の減少部分列も候補に含む。

## longest_decreasing_subsequence_with_pivot_reset

```cpp
int longest_decreasing_subsequence_with_pivot_reset(
    const vector<int>& values,
    int pivot_index
);
```

`pivot_index` の要素を選んだ場合、その直後に選ぶ要素へは値によらず遷移できる。それ以外の連続する選択要素は、添字が増加し、値が真に減少しなければならない。

## 計算方法

長さごとに、狭義減少部分列の末尾に置ける最大値を保持する。値 $x$ を読むたびに、末尾が $x$ 以下となる最初の位置を降順の二分探索で探して更新する。等しい値は通常の遷移では長さを増やさない。

指定位置で終わる最長の列の長さを $p$ とする。その後の任意の要素をこの列に続けられるため、以降は長さ $p+1$ 以上の範囲だけを探索する。長さ $p$ 以下の列から通常の遷移で得られる長さは高々 $p+1$ なので、この省略で解を失わない。それまでに得た長さ $p$ を超える列は残し、指定位置を使わない解も考慮する。

## 時間計算量・空間計算量

$N$ を `values.size()` とする。

| API | 時間計算量 | 空間計算量 |
| --- | --- | --- |
| `longest_decreasing_subsequence_with_pivot_reset` | $O(N\log N)$ | $O(N)$ |

## 注意点

- `values` は空であってはならない。
- `pivot_index` は 0-indexed で $[0, N)$ に含まれなければならない。
- 長さを `int` で表せない入力には `length_error` を、範囲外の `pivot_index` には `runtime_error` を送出する。
