---
title: Harmonic Number Modulo a Prime (素数を法とする調和数)
documentation_of: ../../../../../src/algorithm/math/number_theory/modular/harmonic_number_mod.hpp
---

素数 $p$ を法として調和数 $H_n = \sum_{i=1}^n i^{-1}$ を求める。$H_0 = 0$ とする。

## API

```cpp
template<int MOD>
Modint<MOD> math::harmonic_number_mod(long long n);
```

## 時間計算量・空間計算量

$m$ を $p^{1/3}$ 以下の最大の $2$ のべきとする。原始根の探索時間を除く。

| 条件 | 最悪時間計算量 | 空間計算量 |
| --- | --- | --- |
| $m \mid (p-1)$ | $O(p^{1/3} \log p)$ | $O(p^{1/3})$ |
| それ以外 | $O(p^{1/3} \log^{4/3} p)$ | $O(p^{1/3} \log^{1/3} p)$ |

$n$ が $0, \ldots, p-1$ 上で一様なとき、平均時間計算量は $O(p^{1/4} \log^{3/2} p)$。

## 注意点

- `MOD` には素数 $p$ を指定する。
- $0 \le n < p$ を満たさない場合は `std::out_of_range` を送出する。
