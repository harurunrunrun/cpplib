---
title: Adaptive Core Cost Scaling (適応的費用スケーリングの内部実装)
documentation_of: ../../../../src/algorithm/matching/flow/adaptive_core_cost_scaling.hpp
---

`adaptive_cost_scaling_detail::Core` は、`AdaptiveMinimumCostBFlow` が実行可能な整数フローを得た後に使う。残余グラフ上で各頂点の正味の流入量を保ちながら、総費用を最小化する。

## 残余容量の扱い

下限 $l$、上限 $h$、現在の流量 $f$ の辺に対して、`add_edge(u, v, h - f, f - l, cost)` で順方向と逆方向の残余容量を登録する。返り値を `id` とすると、`solve()` 後の流量は `h - core.arcs[id].cap` で復元できる。

被約コストから流量を固定できる辺を除き、残余グラフの強連結成分ごとに費用スケーリングを行う。強連結成分をまたぐ辺は閉路に含まれないため、流量を変更する必要がない。

## 計算量

対象成分の頂点数を $V$、元の辺数を $E$ とする。辺の固定判定と強連結成分分解の時間計算量はそれぞれ 1 回あたり $O(V+E)$。多点 Dijkstra 法による大域的なポテンシャル更新は 1 回あたり $O((V+E)\log(2+E))$。全体の記憶領域はグラフの頂点数と辺数の和に比例する。

## 注意点

実行可能流の構築と自己ループの処理は呼び出し側で行う。両方向の残余容量は非負で、和が `long long` に収まる必要がある。被約コストやポテンシャルなどの中間値には `__int128` を使う。
