---
title: Fenwick Tree Row Construction (フェンウィック木の行の構築)
documentation_of: ../../../src/structure/fenwick_tree/fenwick_build.hpp
---

`FenwickTree` と `FenwickTree2D` が共有する内部関数。

## 使い方

`cpplib_detail::build_fenwick_row(row, values)` は、ランダムアクセスイテレータ `row` を先頭とする領域に、長さ $N$ の列 `values` から 1 始まりの Fenwick 木を構築する。呼び出し側で $N+1$ 要素以上を確保する。`row[0]` は変更しない。

## 構築方法

奇数番目のノードは 1 要素だけを保持し、親は直後の偶数番目のノードである。整数型（`bool` を除く）では隣接要素を転記するときにこの親への加算を済ませ、その後は偶数番目のノードだけを昇順に親へ加算する。途中の和は符号なし整数で計算する。それ以外の型では全要素を転記した後、添字の昇順に親へ加算する。

## 計算量

時間計算量は $O(N)$、追加空間計算量は $O(1)$。

## 注意点

`row` の指す領域と入力列は重ねない。二次元では各行の構築後、呼び出し側で行間の加算を行う。
