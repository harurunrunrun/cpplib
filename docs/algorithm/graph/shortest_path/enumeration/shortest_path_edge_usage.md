---
title: Shortest Walk Edge Usage (最短歩道での辺利用判定)
documentation_of: ../../../../../src/algorithm/graph/shortest_path/enumeration/shortest_path_edge_usage.hpp
---

各辺が `source` から `target` への最小コストの歩道（walk）のいずれかに含まれるかを判定する。歩道では頂点と辺の再訪を許す。そのため重み $0$ の閉路が最小コストの歩道上にある場合、最短の単純パスには含まれない閉路上の辺も `used` になりうる。

辺の重みは非負でなければならない。

## 関数

```cpp
template <class T>
ShortestPathEdgeUsageResult<T> shortest_path_edge_usage(
    int n,
    const std::vector<ShortestPathEdgeUsageEdge<T>>& edges,
    int source,
    int target,
    T inf = std::numeric_limits<T>::max() / 4
)
```

`edges` は `ShortestPathEdgeUsageEdge<T>{from, to, cost}` の列で、結果は入力順の添字で対応づける。

戻り値 `ShortestPathEdgeUsageResult<T>` は次のメンバをもつ。

```cpp
T shortest;
bool reachable;
std::vector<char> used;
std::vector<char> unused;
```

- `used[i]`: 辺 `i` が少なくとも 1 つの最小コストの歩道に含まれるなら真。
- `unused[i]`: `used[i]` の否定。
- `reachable`: `target` に到達可能なら真。到達不能ならすべての辺が `unused` になる。
- `shortest`: 最短距離。到達不能なら `inf`。

`inf` は到達不能なときの `shortest` に格納する初期値にすぎず、到達可能な最短距離が `inf` 以上でも正しく扱える。

## アルゴリズム

CSR 形式のグラフで始点から距離だけを 1 回計算し、各頂点への最短距離を $d$ とする。始点から到達可能で $d(u)+w=d(v)$ を満たす辺 $(u,v,w)$ だけを逆向きにたどり、終点から BFS を行う。

最短歩道の各接頭部分は最短なので、歩道上の全辺がこの等式を満たす。逆に、BFS で調べた辺には等式を満たす辺だけで終点に続く経路がある。始点から $u$ までの最短歩道とつなぐと、全体の重みは $d(\mathrm{target})$ になる。重み $0$ の閉路や多重辺も拾うため、頂点の訪問済み判定より先に辺を記録する。

## 時間計算量

$N$ を頂点数、$M$ を辺数として $O((N + M)\log(N + M + 1))$。

最短距離を求めた後の逆向きの隣接リストの構築と BFS は合計 $O(N+M)$。

距離の計算には `DijkstraGraph` を使う。重みが $0$ または $1$ の整数なら 0-1 BFS、最大重みが $2$ 以上 $63$ 以下の整数なら Dial 法を使い、1 回の探索は $O(N+M)$ 時間で終了する。

## 空間計算量

戻り値と 2 つの隣接リストを含めて $O(N + M)$。

## 注意点

- `n` が負、`source`, `target` や辺の端点が $[0, n)$ の範囲外、または負の重みの辺がある場合は `runtime_error` を送出する。
- 距離と辺の重みの加算結果は `T` で表現できなければならない。浮動小数点型では等号判定が丸め誤差の影響を受ける。
