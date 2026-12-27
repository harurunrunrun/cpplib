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

頂点数を $N$、辺数を $M$ とする。未処理の入辺数と、その頂点への辺を前回調べた順番を使い、始点から順に辺を緩和する。この走査で最短距離が確定する場合は $O(N+M)$。途中で行き止まりになった場合や、処理済みの頂点への更新が残る場合は別の方法で計算を続ける。

`path_to(t)` は返す頂点数を $k$ として $O(k+1)$。

## 注意点

辺の重みは符号付き整数とする。重みの絶対値の最大値を $C$ として $\max(N,M)C \le 2^{63}-1$ を仮定する。内部計算には `__int128_t` も使う。

次の場合に `std::out_of_range` を送出する。

- $N$ が $1$ 未満または `INT_MAX / 4` を超える場合。
- 辺数または `reserve_edges(m)` の `m` が $0$ から `INT_MAX - N` までの範囲外の場合。
- 始点、辺の端点、`path_to(t)` の終点が $[0, N)$ の範囲外の場合。ただし、負閉路検出時の `NegativeSSSP::path_to(t)` は `t` を検査せず空列を返す。
