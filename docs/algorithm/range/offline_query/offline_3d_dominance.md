---
title: Offline 3D Dominance Counting (オフライン三次元優越数え上げ)
documentation_of: ../../../../src/algorithm/range/offline_query/offline_3d_dominance.hpp
---

各点 $i$ について、$x_j\le x_i,y_j\le y_i,z_j\le z_i$ を満たす別の点 $j$ の個数を返す。

## API

- `DominancePoint3D`: `long long` の座標 `x`, `y`, `z` を保持する。
- `vector<long long> offline_3d_dominance(const vector<DominancePoint3D>& points)`: 各点の答えを入力順に返す。

## 時間計算量

$O(N\log N+U\log U\log N)$ 時間、$O(N)$ 追加空間である。$N$ は入力点の個数、$U$ は相異なる点の個数とする。同じ座標の点を重み付きの1点にまとめてから、CDQ 分割統治と Fenwick 木で処理する。

座標の辞書順に点を並べたときに $y$ 座標が単調非減少なら、Fenwick 木で1回走査する。この場合の時間は $O(N\log N)$ である。

## 注意点

- 同一点が複数ある場合、それらは互いを数える。自分自身は数えない。
