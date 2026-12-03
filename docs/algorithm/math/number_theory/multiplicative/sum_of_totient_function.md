---
title: Sum of Totient Function (オイラーのトーシェント関数和) [sum_of_totient_function]
documentation_of: ../../../../../src/algorithm/math/number_theory/multiplicative/sum_of_totient_function.hpp
---

オイラーのトーシェント関数の総和 $\Phi(N)=\sum_{i=1}^{N}\varphi(i)$ を法 `MOD` で求める。

## 対応上限

```cpp
inline constexpr std::uint64_t math::sum_totient_function_max_n;
```

この実装が保証する $N$ の最大値 $10^{10}$ を表す定数。

## トーシェント関数の総和

```cpp
template<int MOD = 998244353>
Modint<MOD> math::sum_of_totient_function(std::uint64_t n);
```

$\sum_{i=1}^{n}\varphi(i)$ を `MOD` で割った余りを返す。`n == 0` では $0$ を返し、`n > sum_totient_function_max_n` では `std::invalid_argument` を送出する。

恒等式 $\Phi(x)=x(x+1)/2-\sum_{l=2}^{x}\Phi(\lfloor x/l\rfloor)$ を使う。

$L=\lfloor N^{2/3}\rfloor$ 以下の値は線形篩で前計算する。それより大きい商 $\lfloor N/i\rfloor$ に対する値は、配列の添字 $i$ を降順にたどって求める。
各 $x$ について、$l\le\lfloor\sqrt{x}\rfloor$ の項を個別に処理し、残りは同じ商を持つ区間にまとめる。

## 短い別名

```cpp
template<int MOD = 998244353>
Modint<MOD> math::sum_totient(std::uint64_t n);
```

`sum_of_totient_function<MOD>(n)` と同じ値を返す。例外の条件も同じである。

## 時間計算量・空間計算量

| API | 時間計算量 | 空間計算量（追加領域） |
| --- | --- | --- |
| `sum_totient_function_max_n` | $O(1)$ | $O(1)$ |
| `sum_of_totient_function<MOD>(n)` | $O(n^{2/3})$ | $O(n^{2/3})$ |
| `sum_totient<MOD>(n)` | $O(n^{2/3})$ | $O(n^{2/3})$ |

三角数は $2$ で割ってから剰余をとるので、`MOD` を法とする $2$ の逆元は仮定しない。

## 注意点

- `MOD >= 1` が必要である（`static_assert` で検査する）。
- `n` は `sum_totient_function_max_n` 以下でなければならない。
- 戻り値は数学的な総和を `MOD` で割った余りである。
