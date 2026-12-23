---
title: Dynamic Tree Vertex Path Sum (動的木頂点パス和) [vertex_add_path_sum]
documentation_of: ../../../../src/structure/tree/query/dynamic_tree_vertex_path_sum.hpp
---

形の変わらない無向木の各頂点に加法群の値を持ち、頂点への加算と 2 頂点間のパス上の総和を処理する。
木の辺と根は構築後に変更しない。

## 型

```cpp
DynamicTreeVertexPathSum<T>
```

`T` は零元としてのデフォルト構築、`+=`、減算をサポートする型とする。

## コンストラクタ

```cpp
DynamicTreeVertexPathSum(
    const vector<T>& values,
    const vector<pair<int, int>>& edges,
    int root = 0
)
```

`values[v]` を頂点 `v` の初期値として、`edges` から根 `root` の木を構築する。
`values` の長さを頂点数とし、空でない木では辺をちょうど $N-1$ 本指定する。
空の木では `edges` は空、`root` は `0` とする。

## `size`

```cpp
int size() const
```

頂点数を返す。

## `add`

```cpp
void add(int vertex, const T& delta)
```

頂点 `vertex` の値に `delta` を加える。

## `path_sum`

```cpp
T path_sum(int u, int v) const
```

端点を含む単純パス `u-v` 上の頂点値の総和を返す。

## 仕組み

根から頂点 $v$ までの頂点値の和を $P(v)$ とする。
頂点 $x$ に $d$ を加えると、$x$ の部分木に属する頂点の $P$ だけが $d$ 増える。
HL 分解の順序では部分木が連続するため、その区間の左端に $d$、右端の直後に $-d$ を加える。
この差分配列を Fenwick 木で管理すると、先頭から $v$ の位置までの和が $P(v)$ になる。

$a$ を $u,v$ の最小共通祖先、$p$ を $a$ の親とすると、答えは $(P(u)-P(a))+(P(v)-P(p))$ である。
$a$ が根なら $P(p)=0$ とする。これにより $a$ の値をちょうど一度数える。

## 時間計算量

- コンストラクタ: $O(N)$
- `size`: $O(1)$
- `add`: $O(\log(N+1))$
- `path_sum`: $O(\log(N+1))$

## 空間計算量

木、HL 分解、Fenwick 木を含めて $O(N)$ である。

## 注意点

- 頂点番号は `0` 以上 `size()` 未満でなければならない。
- 辺数、端点、根、連結性、閉路の条件に違反した場合は `runtime_error` を送出する。
- 符号付き整数型では内部の加減算を対応する符号なし整数型で行う。返すパス和は `T` で表せる範囲とする。
