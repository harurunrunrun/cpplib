---
title: Bellman Ford (ベルマン・フォード法) [GRL_1_B]
documentation_of: ../../../../../src/algorithm/graph/shortest_path/source/bellman_ford.hpp
---

単一始点最短路を求める。負の辺を扱え、始点から到達可能な負閉路の影響も検出する。

## 関数

```cpp
template <class T>
BellmanFordResult<T> bellman_ford(
    int n,
    const std::vector<BellmanFordEdge<T>>& edges,
    int source,
    T inf = std::numeric_limits<T>::max() / 4
)
```

`edges` は `BellmanFordEdge<T>{from, to, cost}` の列である。

戻り値 `BellmanFordResult<T>` は次のメンバをもつ。

```cpp
std::vector<T> dist;
std::vector<int> parent;
std::vector<char> reachable;
std::vector<char> negative;
bool has_negative_cycle;
```

- `dist[v]`: 始点から `v` への最短距離。到達不能なら `inf`。`negative[v]` が真の頂点では意味をもたない。
- `parent[v]`: 最短路における `v` の直前の頂点。始点と到達不能な頂点では `-1`。ただし `negative[v]` が真の頂点では意味をもたない。
- `reachable[v]`: 始点から `v` へ到達可能なら真。`inf` は到達不能な頂点の `dist` に格納する初期値にすぎず、到達可能な最短距離が `inf` 以上でも正しく扱える。
- `negative[v]`: 始点から到達可能な負閉路の影響を受け、最短距離が $-\infty$ になる頂点なら真。
- `has_negative_cycle`: `negative` に真の要素が 1 つでもあれば真。

## 負閉路の影響の伝播

頂点数を $N$、辺数を $M$ とする。全辺を 1 周しても距離が更新されなければ、その時点で結果を返す。

$N-1$ 回の緩和後、始点から到達できる頂点を出る辺を調べ、まだ緩和できる辺の終点をキューに入れる。負閉路の影響を受けない頂点では、この時点で最短距離が確定している。一方、到達可能な負閉路上のすべての辺で緩和が不要なら、距離の不等式を閉路に沿って足すと閉路の重みが非負になり矛盾する。したがって、到達可能な各負閉路から少なくとも 1 頂点がキューに入る。

キューが空でなければ有向隣接リストを構築し、多始点 BFS で負閉路の影響を受ける頂点を列挙する。キューに追加する時点で `negative` を真にするため、複数の負閉路から到達できる頂点も 1 回だけ処理する。

## 時間計算量

最短距離の緩和は最悪 $O(NM)$、負閉路の検出と影響の伝播は $O(N+M)$。結果の初期化を含めて全体で最悪 $O(NM+N)$。

## 空間計算量

入力を除き、戻り値を含めて $O(N+M)$。始点から到達可能な負閉路がなければ隣接リストを構築しないため $O(N)$。

## 注意点

- `n` が負、`source` や辺の端点が $[0, n)$ の範囲外なら `runtime_error` を送出する。
- 距離と辺の重みの加算結果は `T` で表現できなければならない。
