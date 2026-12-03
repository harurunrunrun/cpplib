---
title: Product of Polynomial Sequence (多項式列の積) [product_of_polynomial_sequence]
documentation_of: ../../../../src/algorithm/math/polynomial/polynomial_product.hpp
---

複数の多項式を、次数の小さいものから順に組み合わせて掛け合わせる。
係数は定数項から昇冪順に並べる。

## API

```cpp
#include "src/algorithm/math/polynomial/polynomial_product.hpp"

template<int MOD>
math::Polynomial<MOD> math::product_of_polynomial_sequence(
    const std::vector<math::Polynomial<MOD>>& polynomials
);
```

全要素の積を返す。空列の積は $1$、零多項式を含む場合の積は零多項式（空の列）である。
各因子から共通因子としての $x$ の冪を取り出し、積の先頭の零係数にまとめて反映する。定数因子はスカラーとしてまとめ、残りの因子を次数の小さい組から掛ける。合成した因子の順序は、組み合わせる前の次数の合計で決める。

入力因子の有効な係数範囲を参照のまま保持する。小さな直接乗算ではその範囲を使い、NTT に渡す入力因子は必要な時点で係数列を作る。

## API別の時間計算量・空間計算量

多項式の個数を $k$、次数の総和を $D$、入力係数の個数の総和を $S$、長さ $n$ の多項式乗算の時間を $M(n) = O(n \log n)$ とする。

| API | 時間計算量 | 空間計算量（追加領域） |
| --- | --- | --- |
| `product_of_polynomial_sequence` | $O(S+k+M(D+1) \log (k+1))$ | $O(S+k)$ |

## 注意点

乗算は NTT で行うため、必要な 2 の冪の変換長が `MOD - 1` を割り切る必要がある（割り切らない場合は `std::runtime_error`）。
