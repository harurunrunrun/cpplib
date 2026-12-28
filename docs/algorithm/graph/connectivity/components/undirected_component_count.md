---
title: Undirected Component Count (無向グラフの連結成分数) [CAM5]
documentation_of: ../../../../../src/algorithm/graph/connectivity/components/undirected_component_count.hpp
---

無向グラフの連結成分数を、Union-Find（経路半減と union by size）で求める。
根では成分サイズの符号を反転した値を、根以外では親の番号を同じ配列に格納する。
辺が空のときは配列を確保せずに頂点数を返す。

## undirected_component_count

```cpp
int undirected_component_count(
    int vertex_count,
    const vector<pair<int, int>>& edges
);
```

## 引数

- `vertex_count`: 頂点数 $N$。
- `edges`: 0-indexed の端点を持つ無向辺の列。

## 戻り値

孤立頂点を含む連結成分数。

## API別の時間計算量・空間計算量

頂点数を $N$、辺数を $M$、逆アッカーマン関数を $\alpha$ とする。

| API | 時間計算量 | 空間計算量 |
| --- | --- | --- |
| `undirected_component_count` | $O(N + M \alpha(N))$ | $O(N)$ |

## 注意点

- `vertex_count` は非負、各端点は $[0, N)$ でなければならない。違反時は `std::runtime_error` を送出する。
- 自己ループと多重辺を許す。
