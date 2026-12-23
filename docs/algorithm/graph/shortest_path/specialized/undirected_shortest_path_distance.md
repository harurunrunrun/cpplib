---
title: Undirected Shortest Path Distance (無向グラフ二頂点間最短距離) [HIGHWAYS]
documentation_of: ../../../../../src/algorithm/graph/shortest_path/specialized/undirected_shortest_path_distance.hpp
---

非負重みの無向グラフで、指定した 2 頂点間の最短距離を Dijkstra 法で求める。

## `UndirectedShortestPathEdge`

```cpp
template <class T>
struct UndirectedShortestPathEdge {
    int left;
    int right;
    T cost;
};
```

無向辺とその非負のコストを表す。

## `undirected_shortest_path_distance`

```cpp
template <class T>
std::optional<T> undirected_shortest_path_distance(
    int vertex_count,
    const std::vector<UndirectedShortestPathEdge<T>>& edges,
    int source,
    int target
);
```

`source` から `target` までの最短距離を返す。到達不能なら `std::nullopt` を返す。

## アルゴリズム

無向辺を両方向に展開し、頂点ごとの隣接辺を連続した配列に格納する（CSR 形式）。全辺を検査した後、始点と終点が同じなら $0$ を返す。

`bool` を除く整数型では、始点と終点それぞれに radix heap を用意し、双方向 Dijkstra 法を実行する。両方向から同じ頂点に到達するたびに、それぞれの距離の和で答えの上界 $U$ を更新する。最初の合流で最短距離が決まるとは限らない。

両キューの最小距離を $a,b$ とする。始点側と終点側で確定済みの頂点どうしを結ぶ辺があれば、その辺を通る候補はすでに上界に反映されている。それ以外の未検討の経路はどちらの側でも未確定の頂点を通るため、長さは $a+b$ 以上である。したがって $a+b \ge U$ で探索を終了できる。上界の判定には減算を用いてオーバーフローを避ける。

その他の型では辺の重みを足す順序を保つため、始点側からのみ探索し、終点の最短距離が確定した時点で終了する。

## 時間計算量

頂点数を $N$、辺数を $M$ とする。CSR の構築には $O(N+M)$ かかる。

- 整数型（`bool` を除く）では、距離のビット幅を $W$ として全体で $O(N + MW)$。
- その他の型では、全体で $O((N + M)\log(N + M + 1))$。

## 空間計算量

$O(N + M)$

## 注意点

- `vertex_count` は正で、`source`, `target` と辺の端点は $[0, N)$ の範囲内でなければならない。
- 辺のコストは非負でなければならない。
- これらの前提に違反すると `runtime_error` を送出する。
- 整数型（`bool` を除く）では `T` の最大値を超える候補を無視する。最短距離が最大値と等しい場合はその値を返し、最大値を超える場合は `std::nullopt` を返す。
- その他の型では、距離の加算結果は `T` で表現できなければならない。
