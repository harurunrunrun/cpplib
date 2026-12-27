---
title: Negative-Weight Single-Source Shortest Paths (負辺あり単一始点最短経路)
documentation_of: ../../../../../src/algorithm/graph/shortest_path/source/negative_sssp.hpp
---

負の辺を含む重み付き有向グラフの単一始点最短路を求める。始点から到達可能な負閉路も検出する。

## 関数

```cpp
template <class Edge>
NegativeSSSP(
    const std::vector<std::vector<Edge>>& graph,
    int source
)
```

`graph[v]` は頂点 `v` から出る辺の列で、各辺を `(to, cost)` の順に与える。`Edge` には `std::pair<int, long long>` や、行き先と重みをこの順にもつ構造体を使える。

`NegativeSSSP` は次のメンバをもつ。

```cpp
std::vector<long long> dist;
std::vector<int> parent;
bool has_negative_cycle;
std::vector<int> path_to(int t) const;
```

- `dist[v]` は始点から `v` への最短距離。到達不能なら `NegativeSSSP::INF`（`LLONG_MAX`）。
- `parent[v]` は最短路における `v` の直前の頂点。始点では `source`、到達不能なら `-1`。
- `has_negative_cycle` は始点から到達可能な負閉路があるときに真。このとき `dist` と `parent` は空になる。
- `path_to(t)` は始点から `t` への最短路を頂点列で返す。到達不能または負閉路検出時は空列を返す。

辺を 1 本ずつ追加する場合は `NegativeSSSP::Solver` を使う。

- `NegativeSSSP::Solver g(n, seed)` は頂点数 `n` のグラフを構築する。乱数のシード `seed` は省略できる。
- `g.reserve_edges(m)` は辺 `m` 本分の領域を確保する。
- `g.add(u, v, cost)` は `u` から `v` へ重み `cost` の辺を追加する。
- `g.run(s)` と `g.run_integer(s)` は始点 `s` からの最短距離を `std::vector<long long>` で返す。負閉路検出時は空列を返す。どちらか一方を 1 回だけ呼ぶ。
- `g.path_to(t)` は始点から `t` への最短路を頂点列で返す。

## 使用例

```cpp
std::vector<std::vector<std::pair<int, long long>>> graph(3);
graph[0].emplace_back(1, 4);
graph[0].emplace_back(2, 1);
graph[1].emplace_back(2, -7);
NegativeSSSP result(graph, 0);
auto d = result.dist[2];       // -3
auto path = result.path_to(2); // {0, 1, 2}
```

## 時間計算量

頂点数を $N$、辺数を $M$、辺の重みの絶対値の上限を $W \ge 1$、復元する経路の頂点数を $L$ とする。

- `NegativeSSSP(graph, source)` は期待 $O(N(N+M)\log(2+NW))$。
- `Solver(n, seed)` は $O(N)$。
- `reserve_edges(m)` は $O(1+m)$。
- `add(u, v, cost)` は償却 $O(1)$。
- `run(s)` と `run_integer(s)` はそれぞれ期待 $O(N(N+M)\log(2+NW))$。
- `path_to(t)` は $O(1+L)$。

## 注意点

なし。
