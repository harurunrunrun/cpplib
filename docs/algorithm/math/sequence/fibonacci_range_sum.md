---
title: Fibonacci Range Sum (Fibonacci 列の区間和) [FIBOSUM]
documentation_of: ../../../../src/algorithm/math/sequence/fibonacci_range_sum.hpp
---

Fibonacci 列の閉区間の和を、指定した法で返す。
$\sum_{i=0}^{k} F_i = F_{k+2} - 1$ を用い、$F_n$ は fast doubling で求める。

## API

```cpp
std::uint64_t math::fibonacci_range_sum(
    std::uint64_t left,
    std::uint64_t right,
    std::uint64_t modulus = 1'000'000'007
);
```

## 引数・戻り値

- `left`, `right`: 0-indexed の閉区間 `[left, right]`。
- `modulus`: 正の法。省略時は $10^9+7$。
- 戻り値: $F_0 = 0$, $F_1 = 1$ としたときの $\sum_{i=\mathrm{left}}^{\mathrm{right}} F_i \bmod \mathrm{modulus}$。

## 計算方法

閉区間の和は $F_{\mathrm{right}+2}-F_{\mathrm{left}+1}$ に等しい。2 つの添字を 2 進数で見て、最上位側で共通する部分の計算を 1 回だけ行う。異なる最上位ビットから先は同じ Fibonacci 数の対を起点に各添字の残りを処理する。単一区間（左右端が等しい場合）はその項を直接求める。

法が $2^{31}$ 以下なら剰余 2 個の平方和が 64 ビットに収まるため、積と平方和を `std::uint64_t` で計算する。それより大きい法では `unsigned __int128` を使う。

## API別の時間計算量・空間計算量

| API | 時間計算量 | 空間計算量 |
| --- | --- | --- |
| `fibonacci_range_sum(left, right, modulus)` | $O(\log(\mathrm{right}+2))$ | $O(1)$ |

## 注意点

- `left > right` または `modulus == 0` なら `std::invalid_argument` を送出する。
- `right <= UINT64_MAX - 2` かつ $\mathrm{modulus} \le 2^{63}$ を前提とする。
