---
title: Dynamic Lazy Segment Tree (動的遅延セグメント木)
documentation_of: ../../../../src/structure/segtree/dynamic/dynamic_lazysegtree.hpp
---

大きな添字範囲を扱い、ノードを必要な部分だけ疎に確保する遅延セグメント木である。

保留中の作用がある場合にだけ子へ伝播する。子が未確保の部分木では、`get` と `prod` は作用と対象区間の長さから集約値を直接計算する。

## API

```cpp
template<auto Monoid, long long MAX_SIZE = -1>
struct DynamicLazySegtree;

explicit DynamicLazySegtree(long long n = MAX_SIZE)
void set(long long k, const S& value)
S get(long long k) const
S prod(long long l, long long r) const
S all_prod() const
void apply(long long k, const T& action)
void apply(long long l, long long r, const T& action)
long long max_right(long long l, auto predicate, auto&&... args) const
long long min_left(long long r, auto predicate, auto&&... args) const
```

`S` は値の型、`T` は作用の型である。

- 添字の範囲は $[0, n)$（$n$ はコンストラクタの引数）で、まだ生成されていない点の値は単位元 `Monoid.e()` である。
- `set` / `get` は 1 点を、`prod` は半開区間 `[l, r)` の積を、`all_prod` は全体の積を扱う。
- `apply` は 1 点または半開区間 `[l, r)` に `action` を作用させる。
- `max_right` と `min_left` は、区間積に対する単調な述語を満たす境界をそれぞれ求める。述語は単位元に対して真を返す必要がある。

## 時間計算量

- コンストラクタ: $O(1)$
- `set`, `get`, 1 点の `apply`, 区間の `apply`, `prod`, `max_right`, `min_left`: $O(\log n)$
- `all_prod`: $O(1)$

更新 1 回で作られるノード数は $O(\log n)$ である。保存領域は生成したノード数を $K$ として $O(K)$ で、各操作の再帰スタックは $O(\log n)$、それ以外の追加の空間計算量は $O(1)$ である。

## 注意点

- 固定容量の場合は `0 <= n <= MAX_SIZE`、容量を省略する場合は `0 <= n < 0x3FFFFFFFFFFFFFFF` を要求する。点・区間の範囲違反では `std::runtime_error` を、ノードの確保に失敗すると `std::bad_alloc` を送出する。
- `Monoid` は作用付きモノイドの契約を満たす必要がある。
- コピーはできない。

## 容量を省略する場合

`MAX_SIZE` のデフォルトは `-1` である。`DynamicLazySegtree<Monoid> tree(n);` のように容量を省略すると、添字範囲を実行時に指定する。コンストラクタのデフォルトは `n = 0` である。どちらの指定方法でも、生成したノードのアドレスを維持できる領域にブロック単位で保持する。
