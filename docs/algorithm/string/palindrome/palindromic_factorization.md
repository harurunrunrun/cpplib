---
title: Palindromic Factorization (回文分解)
documentation_of: ../../../../src/algorithm/string/palindrome/palindromic_factorization.hpp
---

文字列を連続する回文に分割するときの最小の因子数と、その分割の一例を求める。
回文木の series link 上で動的計画法を行う。

## API

```cpp
struct PalindromicFactorizationResult {
    int factor_count = 0;
    std::vector<std::pair<int, int>> factors;
};

PalindromicFactorizationResult palindromic_factorization(
    const std::string& text
)
```

`factor_count` は最小の因子数、`factors` は各因子を元の文字列上の半開区間 `[l, r)` として左から順に並べたものである。
空文字列では因子数 0、区間の列は空である。

## 時間計算量・空間計算量

$N=\lvert \mathrm{text}\rvert$、文字の種類の上限を $\sigma=256$ とする。回文木は根の遷移を配列で、それ以外の遷移を実際に存在する辺の列として格納する。

| API | 時間計算量 | 空間計算量 |
| --- | --- | --- |
| `palindromic_factorization` | $O(N\log(N+1)+\sigma N)$ | $O(N+\sigma)$ |

## 注意点

最適な分割が複数ある場合は、そのうちの 1 つを返す。
長さが `INT_MAX - 2` を超える場合は `std::length_error` を送出する。
