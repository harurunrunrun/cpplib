---
title: LCA Subtree Distinct Colors (LCA 部分木色数) [ADAORANG]
documentation_of: ../../../../src/algorithm/tree/query/lca_subtree_distinct_colors.hpp
---

2 頂点の LCA を根とする部分木に現れる、相異なる色の個数を返す静的な構造である。

## API

### `LcaSubtreeDistinctColors<Color, MAX_SIZE>(vertex_colors)`

```cpp
template<class Color, int MAX_SIZE = -1>
struct LcaSubtreeDistinctColors;
explicit LcaSubtreeDistinctColors(const std::vector<Color>& vertex_colors);
```

各頂点の色を保持する。時間計算量は $O(n)$ である。
`MAX_SIZE` を省略する（`-1` にする）と、実行時のサイズに合わせて `std::vector` を使う。明示すると Euler ツアーと部分木の色数の保存に固定容量の配列を使う。

```cpp
LcaSubtreeDistinctColors<int> dynamic(colors);
LcaSubtreeDistinctColors<int, 100000> fixed(colors);
```

### `add_edge(left, right)`

無向辺を追加する。時間計算量は償却 $O(1)$ である。

### `build(root)`

Euler ツアーで得た行きがけ順を使って LCA の索引を作り、各部分木の色数を計算する。構築時間はハッシュ表の操作を平均定数時間として $O(n\log n)$、保持する領域は $O(n\log n)$ である。

行きがけ順で $i<j$ 番目の頂点について、$i+1$ 番目から $j$ 番目までの頂点の親はすべて LCA の部分木にあり、LCA 自身も親として現れる。したがって親の行きがけ順の番号の区間最小値から LCA を求められる。この区間最小値には Sparse Table を使う。

各頂点に 1 を置き、同じ色の出現を行きがけ順に並べたときに隣り合う各組の LCA で 1 を引く。その後、行きがけ順の逆順で子の値を親に加算する。部分木は行きがけ順の連続区間なので、その中にある色が $k$ 回現れるとき、その色の隣り合う組のうち LCA が部分木内にあるのはちょうど $k-1$ 組である。よってその色の寄与は 1 になる。

### `count_at_lca_subtree(left, right)`

両頂点の LCA を根とする部分木にある相異なる色の個数を返す。時間計算量は $O(1)$ である。

## 注意点

- 辺集合は連結な木でなければならない。固定容量版では頂点数が `MAX_SIZE` 以下でなければならない。
- `build` 前のクエリや範囲外の頂点では `std::runtime_error` を送出する。
