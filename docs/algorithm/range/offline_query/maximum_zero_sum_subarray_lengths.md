---
title: Maximum Zero-Sum Subarray Lengths (区間内ゼロ和部分配列最大長) [ZQUERY]
documentation_of: ../../../../src/algorithm/range/offline_query/maximum_zero_sum_subarray_lengths.hpp
---

各問い合わせ区間に完全に含まれる、総和が $0$ の部分配列の最大長を一括計算する。同じ接頭辞和が現れる位置を昇順で連続領域にまとめる。接頭辞和の値域幅が配列長以下なら最小値を引いて添字とし、それ以外は座標圧縮する。Mo 法で区間を動かし、各接頭辞和に対応する位置列の両端だけを更新する。両端の距離の最大値は平方分割で求める。

## API

### `maximum_zero_sum_subarray_lengths(values, ranges)`

```cpp
vector<int> maximum_zero_sum_subarray_lengths(
    const vector<int>& values,
    const vector<pair<int, int>>& ranges
);
```

`ranges[i] = {left, right}` は半開区間 $[\mathtt{left},\mathtt{right})$ を表す。該当する空でない部分配列がなければ $0$ を返す。

## 時間計算量

要素数を $N$、問い合わせ数を $Q$ として、$O((N+Q)\sqrt N+Q\log Q)$。

## 空間計算量

$O(N+Q)$。

## 注意点

- 空区間も指定でき、その答えは $0$ である。
- `0 <= left <= right <= N` を満たさない区間では `runtime_error` を送出する。
- 接頭辞和の個数 $N+1$ と問い合わせ数 $Q$ は `int` で表現できなければならない。超過時には `std::length_error` を送出する。
- 接頭辞和が `long long` で表現できなければならない。
