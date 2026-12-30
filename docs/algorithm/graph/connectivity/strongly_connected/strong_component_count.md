---
title: Strong Component Count (強連結成分数) [TJALG]
documentation_of: ../../../../../src/algorithm/graph/connectivity/strongly_connected/strong_component_count.hpp
---

有向グラフの強連結成分の個数を、再帰を使わない Tarjan 法で求める。逆グラフや成分ごとの頂点一覧は構築しない。

## strong_component_count

```cpp
int strong_component_count(const vector<vector<int>>& graph)
```

## 引数

- `graph`: 0-indexed の頂点からなる有向グラフの隣接リスト。

## 戻り値

強連結成分の個数。

## 計算方法

深さ優先探索の各フレームに頂点、low-link 値、次に調べる辺の位置を保持する。成分が未確定の頂点は別のスタックに積む。探索を終えた頂点の low-link 値が訪問順と一致したら、その頂点までをスタックから取り出して成分数を 1 増やす。確定済みの頂点の訪問順を頂点数に置き換えることで、それらへの辺を low-link 値の更新から除外する。

## API別の時間計算量・空間計算量

頂点数を $N$、辺数を $M$ とする。

| API | 時間計算量 | 空間計算量 |
| --- | --- | --- |
| `strong_component_count` | $O(N + M)$ | $O(N)$ |

## 注意点

- 各辺の行き先は $[0, N)$ でなければならない。違反時は `std::out_of_range` を送出する。
