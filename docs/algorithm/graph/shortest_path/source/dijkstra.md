---
title: Dijkstra (ダイクストラ法) [GRL_1_A]
documentation_of: ../../../../../src/algorithm/graph/shortest_path/source/dijkstra.hpp
---

単一始点最短路を求める。辺の重みは非負でなければならない。整数の距離を radix heap に保持し、同距離の候補は頂点番号の昇順に取り出す。

最短路の復元が不要な場合は、`dijkstra_distances.hpp` の `dijkstra_distances(graph, source)` で距離と到達性だけを計算できる。同じグラフを複数の始点から探索するときは `DijkstraGraph<T>` を一度構築し、`distances(source)` を繰り返し呼ぶと辺の検査と CSR の構築を再利用できる。

## 関数

```cpp
template <class T>
DijkstraResult<T> dijkstra(
    const std::vector<std::vector<DijkstraEdge<T>>>& graph,
    int source,
    T inf = std::numeric_limits<T>::max() / 4
)
```

`graph[v]` は `DijkstraEdge<T>{to, cost}` の列で、頂点 `v` から出る辺を表す。

戻り値 `DijkstraResult<T>` は次のメンバをもつ。

```cpp
std::vector<T> dist;
std::vector<int> parent;
std::vector<char> reachable;
```

- `dist[v]`: 始点から `v` への最短距離。到達不能なら `inf`。
- `parent[v]`: 最短路木における `v` の親。始点と到達不能な頂点では `-1`。
- `reachable[v]`: 始点から `v` へ到達可能なら真。

`inf` は到達不能な頂点の `dist` に格納する初期値にすぎず、到達可能な最短距離が `inf` 以上でも正しく扱える。到達判定には `reachable` を使う。

## 同距離の候補の管理

整数重みでは、現在の最小距離と等しい候補を階層ビット集合に移す。最下層の各ビットは頂点番号に対応し、上の層は直下の各 64 ビット語が空でないかを記録する。距離が真に短くなったときだけ候補を追加するため、同じ距離に同じ頂点の候補が重複することはない。

最小の頂点番号を記憶し、その頂点を取り出したら、空になった語に対応するビットを上の層で消す。最初に空でない語に達したら、そこから各層の最下位の立ったビットをたどって次の最小値を得る。重み $0$ の辺で新たに小さい頂点番号が加わった場合にも、取り出し順を保てる。

## 時間計算量

頂点数を $N$、辺数を $M$ とする。

- 整数の距離を $B$ ビットで表す場合は $O(N + (M+1)(B+\log_{64}(N+1)))$。階層ビット集合の挿入と最小値の取り出しは初期化後、各 $O(1+\log_{64}(N+1))$。
- 二分ヒープを使う場合は $O((N + M)\log (N + M + 1))$。

全辺の検査、優先度付きキューによる探索、長さ $N$ の結果列の構築を含む。

## 空間計算量

戻り値と優先度付きキューを含めて $O(N + M)$。階層ビット集合の領域は必要になったときに一度だけ確保し、距離が変わっても再利用する。

## 注意点

- `source` や辺の行き先が $[0, N)$ の範囲外、または負の重みの辺がある場合は `runtime_error` を送出する。
- 距離と辺の重みの加算結果は `T` で表現できなければならない。
