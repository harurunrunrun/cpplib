---
title: Bipartite Graph Test (二部グラフ判定) [BUGLIFE]
documentation_of: ../../../../../src/algorithm/graph/constraints/coloring/is_bipartite.hpp
---

無向グラフを矛盾なく 2 色で彩色できるかを、BFS で判定する。辺は頂点ごとの範囲を持つ連続領域に格納する。

## is_bipartite

```cpp
bool is_bipartite(
    int vertex_count,
    const vector<pair<int, int>>& edges
);
```

各辺の両端が異なる集合に属するように頂点集合を 2 つに分割できる場合に `true` を返す。非連結グラフにも対応する。

## 引数

- `vertex_count`: 頂点数 $N$。
- `edges`: 0-indexed の端点を持つ無向辺の列。

## 戻り値

グラフが二部グラフなら `true`、そうでなければ `false`。

## API別の時間計算量・空間計算量

頂点数を $N$、辺数を $M$ とする。

| API | 時間計算量 | 空間計算量 |
| --- | --- | --- |
| `is_bipartite` | $O(N + M)$ | $O(N + M)$ |

## 注意点

- `vertex_count` は非負、各端点は $[0, N)$ でなければならない。違反時は `std::runtime_error` を送出する。
- 自己ループを含むグラフでは `false` を返す。
- 多重辺を許す。
