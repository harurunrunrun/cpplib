---
title: Minimum Excluded Value (最小除外値・MEX)
documentation_of: ../../../../src/algorithm/range/static_query/minimum_excluded.hpp
---

整数列に含まれない最小の非負整数（MEX）を求める。

## minimum_excluded

```cpp
template<integral Integer>
size_t minimum_excluded(const vector<Integer>& values)
```

重複を許す。要素数を $N$ とすると答えは高々 $N$ なので、$0$ 以上 $N$ 未満の値だけを記録する。

出現した値に対応するビットを立て、全ビットが 1 のワードを飛ばす。最初に 0 を含むワードの下位から連続する 1 の個数を `std::countr_one` で求める。$N$ が `unsigned long long` のビット数以下なら、1 ワードだけで計算でき、動的なメモリ確保は不要である。

## 時間計算量

$N$ を `values.size()` とする。

| API | 時間計算量 | 空間計算量 |
| --- | --- | --- |
| `minimum_excluded` | $O(N)$ | $O(N)$ |

## 注意点

`Integer` は整数型でなければならない。戻り値は常に $[0,N]$ に入る。
