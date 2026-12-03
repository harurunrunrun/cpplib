---
title: Sparse Determinant (疎行列の行列式) [sparse_matrix_det]
documentation_of: ../../../../../src/algorithm/math/linear_algebra/elimination/sparse_determinant.hpp
---

```cpp
template<class T> struct SparseMatrixEntry{ int row, column; T value; };

template<class T, int MAX_SIZE = -1>
T sparse_determinant(int size, const std::vector<SparseMatrixEntry<T>>& entries,
                     std::uint64_t seed = std::random_device{}());
```

`sparse_determinant<T>(N, entries, seed)` は、`entries` で非零要素を与えた $N \times N$ の疎行列の行列式を求める。同じ位置の要素が重複する場合は値を加算する。十分大きな行列では要素位置の有向グラフを強連結成分に分け、同時に行と列を並べ替えたときの対角ブロックの行列式を掛け合わせる。

`MAX_SIZE` を省略する（`-1`）と内部配列を実行時のサイズに合わせて確保する。`MAX_SIZE` を指定すると、Berlekamp–Massey 法の内部で容量 `MAX_SIZE` の固定長配列を使い、$N$ がそれを超えると例外になる。

```cpp
auto value = sparse_determinant<Mint>(n, entries, seed);
auto fixed_value = sparse_determinant<Mint, 100000>(n, entries, seed);
```

## 時間計算量

入力要素数を $E$ として、最悪で $O(N(E+N))$ 時間。分割した場合は、第 $i$ ブロックの次元を $N_i$、要素数を $E_i$ として $O(N+E+\sum_i N_i(E_i+N_i))$ 時間。追加空間は $O(N+E)$（固定長版では $O(N+E+\texttt{MAX_SIZE})$）。三角行列や要素がない行を含む行列は $O(N+E)$ 時間で処理する。

分割した小さなブロックには Gauss の消去法を使う。Wiedemann 法を使う場合は、入力要素を行ごとに並べ、対角行列による前処理と Berlekamp–Massey 法を適用する。`Modint` では積和を一定数ずつまとめて剰余を取る。

## 注意点

- `T` は素数体の型で、静的メンバ関数 `get_mod()` と四則演算を持つ必要がある。
- Monte Carlo 法では、最小多項式の次数が処理中の行列の次元に満たないとき、独立な前処理でもう 1 回だけ試す。再試行でも次元に満たなければ $0$ を返すため、有限体上での退化により正則行列を誤って $0$ と判定しうる。
- 実行を再現したい場合は `seed` を指定する。
- $N < 0$ または $N >$ `MAX_SIZE` なら `std::length_error`、範囲外の要素位置があれば `std::out_of_range` を送出する。
- $0 \times 0$ 行列の行列式は $1$、非零要素が無い場合は $0$ を返す。
