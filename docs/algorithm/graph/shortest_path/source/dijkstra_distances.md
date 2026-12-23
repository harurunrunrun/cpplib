---
title: Dijkstra Distances (ダイクストラ法による距離計算)
documentation_of: ../../../../../src/algorithm/graph/shortest_path/source/dijkstra_distances.hpp
---

非負重みの有向グラフで最短距離を求める。親の記録と同距離の頂点の整列を省き、重みの範囲に応じて探索方法を選ぶ。最短路を復元する場合は `dijkstra` を使う。

## 隣接リストを直接使う場合

```cpp
template<class T>
DijkstraDistanceResult<T> dijkstra_distances(
    const std::vector<std::vector<DijkstraEdge<T>>>& graph,
    int source,
    T inf = std::numeric_limits<T>::max() / 4
);
```

`graph[v]` は頂点 $v$ から出る辺 `DijkstraEdge<T>{to, cost}` の列。入力を検査し、隣接リストを直接探索する。

- `reachable[v]` は始点から $v$ へ到達できるときに真。
- `dist[v]` は到達可能なら最短距離、到達不能なら `inf`。最短距離が `inf` 以上でも到達できるので、到達判定には `reachable` を使う。

## 同じグラフを繰り返し使う場合

`DijkstraGraph<T>` は構築時に全辺を検査して最大重みを調べ、各頂点から出る辺を連続した領域にまとめて保持する（CSR 形式）。構築後に元のグラフを変更しても影響しない。

- `DijkstraGraph<T> g(graph)` は上記の隣接リストから構築する。
- `DijkstraGraph<T> g(n, edges, reverse = false)` は頂点数 $n$ と、メンバ `int from, to` と `T cost` をもつ辺の `std::vector` から構築する。`reverse` が真ならすべての辺を反転する。
- `g.size()` は頂点数を返す。
- `g.distances(source, inf)` は `dijkstra_distances` と同じ結果を返す。`inf` の既定値も同じ。
- `g.distance(source, target)` は終点の距離が確定した時点で探索を終え、`std::optional<T>` で距離を返す。到達不能なら `std::nullopt`。
- `g.count_within(source, limit)` は最短距離が `limit` 以下の頂点数を返す。上限を超える候補は追加しない。上限が負のときは $0$ を返す。

```cpp
std::vector<std::vector<DijkstraEdge<int>>> graph{
    { {1, 4}, {2, 1} }, {}, { {1, 2} }
};
DijkstraGraph<int> g(graph);
auto d = g.distances(0);        // d.dist[1] == 3
auto back = g.distance(1, 0);   // std::nullopt
int count = g.count_within(2, 2); // 2
```

## 時間計算量

頂点数を $N$、辺数を $M$、最大辺重みを $C$ とする。グラフの構築は $O(N+M)$、`size()` は $O(1)$。各探索の上界は次のとおり。

| 重みの型・範囲 | 探索方法 | 時間計算量 |
| --- | --- | --- |
| 整数、$C \le 1$ | 0-1 BFS | $O(N+M)$ |
| 整数、$2 \le C \le 63$ | Dial 法 | $O(N+M)$ |
| $B$ ビット整数、$C \ge 64$ | radix heap | $O(N+(M+1)B)$ |
| その他 | 二分ヒープ | $O((N+M)\log(N+M+1))$ |

0-1 BFS は現在と次の距離の頂点を 2 つの配列に分けて持つ。Dial 法では、取り出した距離を $d$ とすると未処理の候補の距離は $d$ 以上 $d+63$ 以下なので、距離を $64$ で割った余りで区別できる。空でないバケットを 64 ビットのマスクで管理し、次の距離を定数時間で選ぶ。

## 空間計算量

`DijkstraGraph` の保持領域は $O(N+M)$。1 回の探索が使う追加空間も戻り値を含めて $O(N+M)$。

## 注意点

- 頂点数は非負で `int` に収まるものとする。負の頂点数、範囲外の頂点番号、負の重みには `std::runtime_error` を送出する。隣接リストの頂点数が `int` を超える場合は `std::length_error` を送出する。
- 整数型（`bool` を除く）では距離の上限を超える加算を行わず、その候補を捨てる。表現可能な経路がなければ到達不能として扱う。
- その他の型では距離と重みの加算結果を `T` で表現できるものとする。
