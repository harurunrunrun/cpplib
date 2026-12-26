---
title: Sliding Window MEX (固定長窓MEX)
documentation_of: ../../../../src/algorithm/range/sliding_window/window_mex.hpp
---

長さ `window` の全窓の MEX、またはその最小値を求める。
MEX は窓に含まれない最小の非負整数である。負の値や `window` を超える値は MEX に影響しないため無視される。

## sliding_window_mexes

```cpp
vector<size_t> sliding_window_mexes(const vector<int64_t>& values, size_t window)
```

各窓 `[i, i + window)` の MEX を左端 `i` の昇順に返す。
内部では値域 $\lbrace 0,\dots,K\rbrace$ の `MexMultiset` を用いる。

## minimum_fixed_window_mex

```cpp
size_t minimum_fixed_window_mex(const vector<int64_t>& values, size_t window)
```

最初の窓の MEX を上限として、それより小さい各値の出現位置の間隔を調べる。
同じ値が現れない区間の長さが `window` 以上なら、その値を含まない窓が存在する。
末尾までの区間も含めてこの条件を満たす最小の値を返す。候補がなければ最初の窓の MEX を返す。
最初の窓の MEX は高々 `window` なので、記録する出現位置は `window + 1` 個で足りる。

## 時間計算量

$N$ を `values.size()`、$K$ を `window` とする。

| API | 時間計算量 | 空間計算量 |
| --- | --- | --- |
| `sliding_window_mexes` | $O(N\log K)$ | $O(K)$（戻り値を除く） |
| `minimum_fixed_window_mex` | $O(N)$ | $O(K)$ |

## 注意点

`1 <= window <= values.size()` が必要で、違反時は `std::out_of_range` を送出する。
