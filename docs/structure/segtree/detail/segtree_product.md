---
title: Segment Tree Range Product Internal (セグメント木の区間積の内部実装)
documentation_of: ../../../../src/structure/segtree/detail/segtree_product.hpp
---

`Segtree` と `NoncommutativePrefixProduct` が共有する区間積の内部関数である。

## `cpplib_detail::segtree_product`

`segtree_product<Monoid>(tree, base, left, right)` は、葉が添字 `base` から始まる完全二分木で半開区間 `[left, right)` の積を求める。`base` は 2 の冪であり、範囲は呼び出し側が検査する。空区間では単位元を返す。

葉の添字を $l$ と $r$ とする。区間のすぐ外側にある $l-1$ と $r$ の最上位の異なるビットを求め、$r$ のそれより下位のビットをすべて 0 にすると、区間を左右に分ける境界が得られる。各端点の最下位の立っているビットが、次に使う部分木の葉の数を表す。左側では部分木の積を右に追加し、右側では左に追加するので、可換性は不要である。

## 計算量

モノイド演算を定数時間とすると、使用する部分木の数を $B$ として時間計算量は $O(1+B)$、最悪で $O(1+\log \mathrm{base})$、追加空間計算量は $O(1)$ である。

## 注意点

- 根の添字は 1 とし、要素がない葉には単位元を置く。
- 関数内で範囲検査は行わない。通常は `Segtree::prod` または `NoncommutativePrefixProduct::range_product` を使う。
