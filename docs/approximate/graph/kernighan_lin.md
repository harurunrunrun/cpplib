---
title: Kernighan–Lin Graph Partitioning (Kernighan–Linグラフ分割)
documentation_of: ../../../src/approximate/graph/kernighan_lin.hpp
---

重み付き無向グラフのカット重みを局所的に小さくする Kernighan–Lin 法である。最適解は保証しない。

## `kernighan_lin`

~~~cpp
BipartitionResult kernighan_lin(
    size_t vertex_count,
    const vector<WeightedUndirectedEdge>& edges,
    vector<unsigned char> initial_side,
    size_t maximum_passes = 20
)

BipartitionResult kernighan_lin(
    size_t vertex_count,
    const vector<WeightedUndirectedEdge>& edges,
    size_t maximum_passes = 20
)
~~~

各パスで、異なる側にある未固定の頂点対を利得最大のものから順に選んで仮に交換し、累積利得が最大となる交換列の先頭部分だけを適用する。カット重みが厳密に減らないパスで終了する。交換だけを使うため、初期分割の各側の頂点数は保存される。初期分割を省略した場合は `balanced_bipartition` を使う。利得が等しい場合は頂点番号の組が辞書順最小のものを選ぶ。

頂点 $v$ から反対側への辺重みの和と同じ側への辺重みの和の差を $D(v)$ とし、辺重みを $w(u,v)$ とする。重みは正規化後の値を使い、辺がない場合は $w(u,v)=0$ とする。交換利得 $D(u)+D(v)-2w(u,v)$ は、辺重みが非負なので $D(u)+D(v)$ 以下である。

両側で $D$ が最大の未固定頂点の組を最初に評価する。左側の頂点 $u$ ごとに、右側の未固定頂点での $D$ の最大値を使って利得の上限を求める。上限が現在の最良利得を下回る場合、または同点でも辞書順で勝てない場合は、その頂点の探索を省く。右側の頂点と隣接リストは頂点番号順に走査し、上限に達したらその頂点の探索を打ち切る。

- 時間計算量: $O(N+E\log(E+1)+P(N^3+E))$。$P$ は実行したパス数。平行辺をまとめた後の隣接リストは交換対を 1 組選ぶごとに高々 1 回ずつ走査する
- 追加空間計算量: $O(N+E)$

## 注意点

- 空グラフを許す。頂点数が 2 未満、辺重みの総和が 0、または `maximum_passes == 0` の場合は初期分割をそのまま返す
- 利得は重みを全辺の重み和で正規化して計算し、大きな有限重みによる中間計算のオーバーフローを避ける
- `initial_side` の検査、自己ループ・平行辺・重みの扱いは Weighted Undirected Graph Input と `weighted_cut_weight` に従う
