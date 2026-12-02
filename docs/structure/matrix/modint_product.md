---
title: Modint Matrix Product (剰余付き行列積の内部処理)
documentation_of: ../../../src/structure/matrix/modint_product.hpp
---

`Matrix` と `SquareMatrix` の内部で使う。`Modint<MOD>` の行列積を計算するとき、各行の生の積を 64 ビット整数で加算し、一定の項数ごとに剰余を取る。項数の上限は法から求める。

## 時間計算量・空間計算量

左辺が $N \times K$、右辺が $K \times M$ のとき、時間は $O(NKM)$、追加領域は $O(M)$ である。

## 注意点

- 入力と結果の配列は行優先で、それぞれの行間隔を引数で渡す。
- 結果の配列は入力から独立し、各要素を `Modint<MOD>{}` で初期化して渡す。
