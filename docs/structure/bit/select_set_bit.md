---
title: Select Set Bit (語内の立っているビットの選択)
documentation_of: ../../../src/structure/bit/select_set_bit.hpp
---

64 ビット整数について、下位から数えて指定した順位の立っているビットを求める内部関数。

## 関数

- `cpplib_detail::select_set_bit(word, rank)` は位置を 0 始まりで返す。BMI2 が利用できる x86-64 では PDEP 命令を使う。
- `cpplib_detail::select_set_bit_portable(word, rank)` は順位が 4 未満のときは下位から順に 1 を取り除く。それ以外では各バイトまでの 1 の個数を並列に計算し、対象のバイトとその中での順位から、コンパイル時に生成した 256 行 8 列の表で位置を求める。

## 時間計算量・空間計算量

各関数の時間と追加領域は $O(1)$。表は共有の固定領域（2048 バイト）を使う。

## 注意点

`rank` は 0 始まりであり、`word` に立っているビットの数より小さくなければならない。
