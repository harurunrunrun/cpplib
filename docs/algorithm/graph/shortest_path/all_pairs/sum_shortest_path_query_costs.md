---
title: Sum Shortest Path Query Costs (最短路クエリコスト総和) [ROHAAN]
documentation_of: ../../../../../src/algorithm/graph/shortest_path/all_pairs/sum_shortest_path_query_costs.hpp
---

静的な重み付き有向グラフについて、指定された頂点対の最短距離の総和を求める。行列向け、非負疎グラフ向け、負辺を許す疎グラフ向けの API を使い分けられる。

## `ShortestPathCostQuery`

```cpp
struct ShortestPathCostQuery {
    int from;
    int to;
};
```

総和に加える最短路の始点と終点を表す。

## `ShortestPathCostEdge`

```cpp
template <class T>
struct ShortestPathCostEdge {
    int from;
    int to;
    T cost;
};
```

疎グラフの有向辺を表す。`from` から `to` へ重み `cost` の辺を張る。

## `sum_shortest_path_query_costs`

```cpp
template <class T>
T sum_shortest_path_query_costs(
    std::vector<std::vector<T>> distance,
    const std::vector<ShortestPathCostQuery>& queries,
    const T& inf
);
```

`distance[i][j]` を有向辺 $i \to j$ の重みとし、辺がない要素には `inf` を格納する。Floyd–Warshall 法で全点対最短路を求め、各クエリの最短距離を 1 回ずつ総和に加えて返す。負閉路が存在しても、どのクエリの最短路にも影響しなければ使える。

### 時間計算量

頂点数を $V$、クエリの個数を $Q$ とする。負閉路の有無によらず $O(V^3 + Q)$。Floyd–Warshall 法で負閉路の影響を `next` に記録するため、各クエリの最短距離が定まるかを $O(1)$ で判定できる。

### 空間計算量

$O(V^2)$

## `sum_nonnegative_shortest_path_query_costs`

```cpp
template <class T>
T sum_nonnegative_shortest_path_query_costs(
    int vertex_count,
    const std::vector<ShortestPathCostEdge<T>>& edges,
    const std::vector<ShortestPathCostQuery>& queries,
    const T& inf = std::numeric_limits<T>::max() / 4
);
```

全辺の重みが非負の疎グラフ向けの API である。クエリに現れる相異なる始点数を $s$、終点数を $t$ とする。整数型では $t < s$ なら全辺を反転して終点ごとにクエリをまとめ、それ以外では元の向きで始点ごとにまとめる。元のグラフでの $u$ から $v$ への最短距離は、逆グラフでの $v$ から $u$ への最短距離に等しい。

選んだ向きで `DijkstraGraph` を一度だけ構築し、各グループで距離専用の探索を 1 回行う。同じ頂点対が複数回指定された場合も、指定された回数だけ距離を加算する。浮動小数点型などの非整数型では加算順序を保つため常に始点ごとにまとめる。

### 時間計算量

辺数を $E$、探索回数を $k$ とする。整数型では $k=\min(s,t)$、それ以外では $k=s$ である。1 回の距離探索にかかる時間を $D$ として、全体で $O(V + E + Q + kD)$。最大辺重みが $63$ 以下の整数型では $D=O(V+E)$、より大きな整数重みでは型のビット幅を $B$ として $D=O(V+BE)$ となる。非整数型では $D=O(V + E\log(E+2))$ である。

### 空間計算量

$O(V + E + Q)$

## `sum_shortest_path_query_costs_johnson`

```cpp
template <class T>
T sum_shortest_path_query_costs_johnson(
    int vertex_count,
    const std::vector<ShortestPathCostEdge<T>>& edges,
    const std::vector<ShortestPathCostQuery>& queries,
    const T& inf = std::numeric_limits<T>::max() / 4
);
```

負の辺を許す疎グラフ向けの API である。Bellman–Ford 法でポテンシャル $h$ を求め、元の向きで各辺 $(u,v)$ の重みを $w(u,v)+h(u)-h(v)$ に付け替える。その後、非負辺版と同じ基準で探索方向を選ぶ。どちらの向きでも、元のクエリ $(a,b)$ に対応する探索結果 $d'$ を $d'-h(a)+h(b)$ で元の距離に戻す。

### 時間計算量

非負辺版と同じ記号を用いると、ポテンシャルの計算を含めて $O(V + E + VE + Q + kD)$。$D$ は重みを付け替えたグラフでの探索時間である。

### 空間計算量

$O(V + E + Q)$

## 注意点

- `distance` は正方行列でなければならない。重みがちょうど `inf` の直接辺は表現できない。
- 頂点数は非負で、辺の端点とクエリの端点は $[0, V)$ の範囲内でなければならない。違反時は `runtime_error` を送出する。
- `sum_nonnegative_shortest_path_query_costs` は負の辺を受け付けない（`runtime_error` を送出する）。
- `sum_shortest_path_query_costs_johnson` はグラフのどこにも負閉路が存在してはならない。
- 到達不能なクエリ、行列版の API でクエリに影響する負閉路、Johnson 法で検出した負閉路がある場合は `runtime_error` を送出する。
- 距離の計算結果と総和は `T` で表現できなければならない。
- `T` は加減算、比較、`T(0)` を提供する数値型でなければならない。浮動小数点型では丸め誤差により Johnson 法の付け替え後の重みがわずかに負になり `runtime_error` となる場合があるため、整数型を推奨する。
