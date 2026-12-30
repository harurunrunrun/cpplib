---
title: Articulation Vertex Count (関節点数) [SUBMERGE]
documentation_of: ../../../../../src/algorithm/graph/connectivity/decomposition/articulation_vertex_count.hpp
---

無向グラフの関節点の個数を、Lowlink 法で求める。明示的なスタックで各連結成分を深さ優先探索し、橋や関節点の一覧を作らずに関節点の個数だけを集計する。

## articulation_vertex_count

```cpp
int articulation_vertex_count(
    int vertex_count,
    const vector<pair<int, int>>& edges
)
```

## 引数

- `vertex_count`: 頂点数 $N$。
- `edges`: 0-indexed の端点を持つ無向辺の列。

## 戻り値

削除すると連結成分数が増える頂点（関節点）の個数。

## API別の時間計算量・空間計算量

頂点数を $N$、辺数を $M$ とする。

| API | 時間計算量 | 空間計算量 |
| --- | --- | --- |
| `articulation_vertex_count` | $O(N + M)$ | $O(N + M)$ |

## 注意点

- `vertex_count` は非負、端点は $[0, N)$ でなければならない。違反時は `std::runtime_error` を送出する。
- 多重辺はそれぞれ別の辺として扱う。
- 自己ループは端点を検査してから除外する。辺数が `int` の上限を超えると `std::length_error` を送出する。

## 判定方法

DFS の根は子が 2 個以上なら関節点になる。根以外の頂点 $v$ は、ある子 $u$ の部分木から $v$ より前の祖先に戻れない場合に関節点になる。条件は $low[u] \ge ord[v]$ であり、複数の子が条件を満たしても $v$ は 1 回だけ数える。

親へ戻る辺も走査すると $low[u]$ は最大でも $ord[v]$ になるが、上の不等式の真偽は変わらない。このため隣接先の頂点番号だけを保存し、辺番号を省ける。
