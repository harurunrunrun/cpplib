---
title: Persistent Fenwick Tree (永続Fenwick木)
documentation_of: ../../../src/structure/fenwick_tree/persistent_fenwick_tree.hpp
---

任意の過去のバージョンから分岐して更新できる、完全永続な Fenwick Tree。内部では一点加算・区間和を持つ永続セグメント木で実装する。

## API

```cpp
template<class T> class PersistentFenwickTree;
```

- `explicit PersistentFenwickTree(int n)`: 長さ $n$ の零列をバージョン $0$ として構築する。
- `int size() const`、`int version_count() const`: 列の長さ、バージョン数を返す。
- `int add(int base_version, int position, const T& delta)`: バージョン `base_version` の `position` 番目に `delta` を加えた新しいバージョンを作り、その番号を返す。
- `int add(int position, const T& delta)`: 最新のバージョンをもとに加算する簡便版。
- `T prefix_sum(int version, int right) const`、`T sum(int version, int left, int right) const`: 指定したバージョンの $[0, \mathrm{right})$、$[\mathrm{left}, \mathrm{right})$ の和を返す。

## 内部実装

更新位置が 1 種類しかない部分木では、位置と和だけを 1 ノードに保存する。異なる位置の更新が入った時点で必要な区間を分割する。古いノードには書き込まず、新しい版の経路を根から順に追加する。

整数型（`bool` を除く）の区間和は両端に共通する経路を一度だけたどる。左右に分かれたら左の部分木の接尾辞と右の部分木の接頭辞を符号なし整数で集計する。浮動小数点型などでは加算順序を保つため、従来どおり 2 つの接頭辞の和の差を取る。

## 時間計算量

- 構築: $O(1)$
- `add`: $O(\log N)$。ノードを $O(\log N)$ 個追加する
- `prefix_sum`、`sum`: $O(\log N)$
- `size`、`version_count`: $O(1)$

## 空間計算量

$O(V + U\log N)$（$V$ はバージョン数、$U$ は `add` の回数）。

## 注意点

- 更新後も、もとにしたバージョンを含む既存のすべてのバージョンは変化しない。
- `T` には `T{}`、加算、減算が使える型を用いる。
- 負の長さは `std::invalid_argument` を、長さ `INT_MAX` は `std::length_error` を送出する。
- 不正なバージョン・位置・区間は `std::out_of_range` を送出する。
