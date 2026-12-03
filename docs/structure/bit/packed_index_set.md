---
title: Packed Index Set (階層ビット集合)
documentation_of: ../../../src/structure/bit/packed_index_set.hpp
---

既知の範囲にある整数の存在を、64 ビットの語で保持する内部構造。上位の階層は下位の各語が空でないかを保持する。

## 関数

- `cpplib_detail::PackedIndexSet(n)` は $[0,n)$ の空集合を作る。
- `set(i, present)` は整数 `i` の有無を変更する。
- `next(i)` は `i` 以上の存在する最小値を返す。該当する値がなければ `n` を返す。

## 時間計算量

語長を $W=64$ とすると、構築は $O(1+N/W)$、更新と探索は $O(1+\log_W(N+1))$。

## 空間計算量

追加空間は $O(1+N/W)$。

## 注意点

- `n` は非負で、`set(i, present)` の `i` は $[0,n)$ の範囲内でなければならない。
- `next(i)` は非負の添字を受け取る。
