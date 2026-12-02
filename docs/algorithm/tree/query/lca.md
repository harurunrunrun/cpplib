---
title: Lowest Common Ancestor (最小共通祖先) [ABC014_4] [GRL_5_C] [lca]
documentation_of: ../../../../src/algorithm/tree/query/lca.hpp
---

根付き木上の最小共通祖先、頂点間距離、祖先方向への移動を扱う。
DFS の先行順で各頂点の親の訪問番号を並べ、区間最小値クエリ（RMQ）用の Sparse Table を構築する。2頂点のうち先に訪れた頂点の直後から、後に訪れた頂点までの区間を取る。この区間で最も小さい親の訪問番号が最小共通祖先を指す。最小共通祖先と距離のクエリは最悪 $O(1)$ である。
祖先方向への移動には、木の最大深さに応じた段数のダブリングの表を使う。

## API

### `LowestCommonAncestor(n = 0)`

頂点集合を $[0,n)$ とする空の無向グラフを構築する。

### `size()`

頂点数 $n$ を返す。

### `add_edge(u, v)`

無向辺 $\lbrace u,v\rbrace$ を追加する。追加後は `build` を再実行する必要がある。

### `build(root = 0)`

追加済みの辺が連結な木をなすことを検査し、`root` を根として親、深さ、先行順に基づく RMQ、ダブリングの表を構築する。
同じ木を別の根で再構築してもよい。空の木では何も構築せずに正常終了する。

### `parent(v)`

根付き木における `v` の親を返す。根では $-1$ を返す。

### `depth(v)`

根から `v` までの辺数を返す。

### `jump(v, k)`

`v` から親方向へちょうど $k$ 辺進んだ頂点を返す。$k=0$ なら `v` を返す。

### `lca(u, v)`

`u` と `v` の最小共通祖先を返す。

### `dist(u, v)`

`u` と `v` を結ぶ単純パスの辺数を返す。

### `path_vertex_count(u, v)`

`u` と `v` を結ぶ単純パス上の頂点数を、両端を含めて返す。

### `is_on_path(u, v, p)`

頂点 `p` が `u` と `v` を結ぶ単純パス上にあるとき、かつそのときに限り `true` を返す。端点も含む。

## 時間計算量

- `LowestCommonAncestor(n)` は $O(N)$。
- `size()`: $O(1)$
- `add_edge(u, v)`: 償却 $O(1)$
- `build`: $O(N\log(N+1))$
- `parent(v)`, `depth(v)`: $O(1)$
- `jump(v, k)`: $O(\log(N+1))$
- `lca(u, v)`, `dist(u, v)`, `path_vertex_count(u, v)`, `is_on_path(u, v, p)`: $O(1)$

## 空間計算量

隣接リスト、$N-1$ 個の親の番号に対する Sparse Table、ダブリングの表を含めて $O(N\log(N+1))$ である。

## 注意点

`parent`、`depth`、`jump`、`lca`、`dist`、
`path_vertex_count`、`is_on_path` の前に、最後に辺を追加した後で `build` を完了させる。
頂点と根は範囲内でなければならず、空でない入力は自己ループや多重辺を含まない無向連結木でなければならない。

負の $n$ または $k$、範囲外の頂点または根、$k>\mathrm{depth}(v)$、`build` 前のクエリ、辺数・閉路・連結性に違反する入力では `std::runtime_error` を送出する。
