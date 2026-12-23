---
title: Dynamic Tree Edge Path Sum (動的木辺パス和) [ABC294_G]
documentation_of: ../../../../src/structure/tree/query/dynamic_tree_edge_path_sum.hpp
---

静的な無向木の辺重みを変更しながら、2 頂点間の単純パス上の辺重みの総和を求める。
辺番号はコンストラクタに渡した順番で固定される。

## 型

```cpp
DynamicTreeEdgePathSum<T>
```

`T` は零元としてのデフォルト構築、`+=`、減算をサポートする加法群の型とする。

## コンストラクタ

```cpp
DynamicTreeEdgePathSum(
    int vertex_count,
    const vector<tuple<int, int, T>>& edges,
    int root = 0
)
```

`vertex_count` 頂点の木を構築する。`edges[i]` は辺 `i` の両端点と初期重みである。
`root` は内部の HL 分解にのみ使われ、各 API の結果には影響しない。

## `size`

```cpp
int size() const
```

頂点数を返す。

## `edge_count`

```cpp
int edge_count() const
```

辺数を返す。

## `edge_value`

```cpp
const T& edge_value(int edge) const
```

辺 `edge` の現在の重みへの参照を返す。

## `set_edge`

```cpp
void set_edge(int edge, const T& value)
```

辺 `edge` の重みを `value` に置き換える。

## `path_sum`

```cpp
T path_sum(int u, int v) const
```

単純パス `u-v` 上にある辺重みの総和を返す。`u == v` なら `T{}` を返す。

## 仕組み

根から頂点 $v$ までの辺重みの和を $P(v)$ とする。
辺の重みが $d$ 増えると、子側の端点を根とする部分木に属する頂点の $P$ だけが $d$ 増える。
HL 分解の順序では部分木が連続するため、その区間の左端に $d$、右端の直後に $-d$ を加える。
この差分配列を Fenwick 木で管理すると、先頭から $v$ の位置までの和が $P(v)$ になる。

$a$ を $u,v$ の最小共通祖先とすると、答えは $(P(u)-P(a))+(P(v)-P(a))$ である。
根から $a$ までの共通部分を両方の経路から除くため、$a$ とその親を結ぶ辺は含まれない。

## 時間計算量

- コンストラクタ: $O(N)$（Fenwick 木は値を並べてから線形時間で構築する）
- `size`, `edge_count`, `edge_value`: $O(1)$
- `set_edge`: $O(\log(N+1))$
- `path_sum`: $O(\log(N+1))$

## 空間計算量

木、HL 分解、Fenwick 木を含めて $O(N)$ である。

## 注意点

- 非空木では `edges.size() == vertex_count - 1` であり、辺集合は連結かつ非巡回でなければならない。
- 頂点番号は `0` 以上 `size()` 未満、辺番号は `0` 以上 `edge_count()` 未満でなければならない。
- 木・添字・根の前提違反では `runtime_error` を送出する。
- 符号付き整数型では内部の加減算を対応する符号なし整数型で行う。返すパス和は `T` で表せる範囲とする。
