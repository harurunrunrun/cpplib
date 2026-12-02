---
title: q-Binomial Coefficient Modulo a Prime (素数を法とするq二項係数) [q_binomial_coefficient_prime_mod]
documentation_of: ../../../../src/algorithm/math/combinatorics/q_binomial_prime_mod.hpp
---

素数 $p$ と $0 \leq q < p$ を固定し、Gauss の二項係数（$q$ 二項係数）$\binom{n}{k}_q$ を $p$ で割った余りを求める。

$[i]_q=1+q+\cdots+q^{i-1}$ に対して、階乗 $[i]_q!=\prod_{j=1}^{i}[j]_q$ を前計算する。$[D]_q=0$ となる最小の正整数 $D$ が前計算範囲内に存在する場合は、$q$-Lucas の定理 $\binom{aD+b}{cD+d}_q=\binom{a}{c}\binom{b}{d}_q \pmod p$ を $0\leq b,d<D$ で使う。

## `QBinomialPrimeMod`

```cpp
QBinomialPrimeMod(
    std::uint32_t prime_modulus,
    std::uint32_t q,
    std::size_t maximum_n
)
```

$0 \leq n \leq$ `maximum_n` のクエリに答えるための前計算を行う。`prime_modulus` は素数、`q < prime_modulus`、`maximum_n < prime_modulus` でなければならず、満たさない場合は `std::invalid_argument` を送出する。

`maximum_n` を $L$ とする。構築時間は $O(\sqrt p + L)$（素数判定が試し割り）、空間計算量は $O(L)$ である。$D$ が範囲内にある場合、階乗表の要素数は実際には $O(D + L/D)$ となる。

前計算の剰余には法の固定小数点逆数を再利用する。$q=0$ では表の構築を省略し、追加領域は $O(1)$ となる。$q=1$ では通常の階乗表を構築する。

### `modulus`

```cpp
std::uint32_t modulus() const noexcept
```

法 $p$ を返す。時間計算量・空間計算量（追加領域）は $O(1)$。

### `base`

```cpp
std::uint32_t base() const noexcept
```

$q$ を返す。時間計算量・空間計算量（追加領域）は $O(1)$。

### `maximum_n`

```cpp
std::size_t maximum_n() const noexcept
```

構築時に指定した `maximum_n` を返す。時間計算量・空間計算量（追加領域）は $O(1)$。

### `period`

```cpp
std::size_t period() const noexcept
```

$[D]_q=0$ となる最小の正整数 $D$ が `maximum_n` 以下なら $D$ を、存在しなければ $0$ を返す。時間計算量・空間計算量（追加領域）は $O(1)$。

### `binomial`

```cpp
std::uint32_t binomial(std::size_t n, std::size_t k) const
```

$\binom{n}{k}_q \bmod p$ を返す。$k > n$ なら $0$ を返す。`n > maximum_n` なら `std::out_of_range` を送出する。

時間計算量・空間計算量（追加領域）は $O(1)$。

## 注意点

- 中間の積は `uint64_t` で計算するため、`uint32_t` の範囲の素数で利用できる。
- $q = 0$ のときは $[i]_q = 1$、$q = 1$ のときは $[i]_q = i$ となり、いずれも $L < p$ の範囲では $D$ は存在しない（`period()` は $0$）。
