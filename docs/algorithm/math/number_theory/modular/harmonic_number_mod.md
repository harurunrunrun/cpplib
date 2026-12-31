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

同じ法・スレッドでの呼び出しを考える。原始根の探索時間を除く。

- 1 回の最悪時間計算量は $O(p^{1/3} \log p)$。
- $n$ が $0, \ldots, p-1$ 上で一様なとき、初回の平均時間計算量は $O(p^{1/4} \log^{3/2} p)$。
- $Q$ 回の合計時間計算量は $O((p^{2/3} + Qp^{1/6}) \log p)$。
- 空間計算量は初回 $O(p^{1/3})$、最大 $O(p^{2/3})$。

## 注意点

- `MOD` には $2^{31}$ 未満の素数 $p$ を指定する。
- $0 \le n < p$ を満たさない場合は `std::out_of_range` を送出する。
