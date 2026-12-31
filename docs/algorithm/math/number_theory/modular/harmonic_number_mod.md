---
title: Harmonic Number Modulo a Prime (素数を法とする調和数)
documentation_of: ../../../../../src/algorithm/math/number_theory/modular/harmonic_number_mod.hpp
---

素数 $p$ を法として調和数 $H_n = \sum_{i=1}^n i^{-1}$ を求める。$H_0 = 0$ とする。

## API

```cpp
template<int MOD>
Modint<MOD> math::harmonic_number_mod(long long n);

template<int MOD>
std::vector<Modint<MOD>> math::harmonic_numbers_mod(const std::vector<long long>& queries);
```

`harmonic_numbers_mod` は各 $n$ に対する $H_n$ を入力順に返す。

## 時間計算量・空間計算量

$Q$ をクエリ数とする。原始根の探索時間を除く。

### harmonic_number_mod

- 1 回の最悪時間計算量は $O(p^{1/3} \log p)$。
- $n$ が $0, \ldots, p-1$ 上で一様なとき、初回の平均時間計算量は $O(p^{1/4} \log^{3/2} p)$。
- 同じ法・スレッドでの $Q$ 回の合計時間計算量は $O((p^{2/3} + \min(Qp^{1/6}, p^{3/4}) + Qp^{1/8}) \log p)$。
- 空間計算量は初回 $O(p^{1/3})$、最大 $O(p^{3/4})$。

### harmonic_numbers_mod

- 時間計算量は $O((p^{1/2} + p^{1/3}Q^{2/3}) \log p + Q)$。
- 追加空間計算量は $O(p^{1/2} + Q)$。

## 注意点

- `MOD` には $2^{31}$ 未満の素数 $p$ を指定する。
- $0 \le n < p$ を満たさない場合は `std::out_of_range` を送出する。
