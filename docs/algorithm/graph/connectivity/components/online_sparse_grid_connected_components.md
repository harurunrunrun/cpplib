---
title: Online Sparse Grid Connected Components (疎なグリッドのオンライン動的連結成分)
documentation_of: ../../../../../src/algorithm/graph/connectivity/components/online_sparse_grid_connected_components.hpp
---

縦 $H$、横 $W$ のグリッドで障害物を 1 マスずつ追加・削除し、指定した空きマスの上下左右 4 近傍連結成分のサイズを求める。各操作を受け取った順に処理する。

## API

```cpp
OnlineSparseGridConnectedComponents(
    int height, int width, int max_obstacles,
    const std::vector<std::pair<int, int>>& obstacles = {}
);

bool add_obstacle(int row, int col);
bool erase_obstacle(int row, int col);
long long component_size_at(int row, int col) const;
```

- `max_obstacles` は同時に置ける障害物の個数の上限である。`obstacles` に初期状態の障害物の座標を渡せる。
- `add_obstacle` と `erase_obstacle` は指定マスをそれぞれ障害物と空きマスにする。状態が変わった場合に `true`、既にその状態なら `false` を返す。
- `component_size_at` は指定マスが属する成分のマス数を返す。障害物または範囲外なら `0` を返す。

## 使用例

```cpp
OnlineSparseGridConnectedComponents grid(3, 3, 3);
for(int col = 0; col < 3; ++col) grid.add_obstacle(1, col);
// grid.component_size_at(0, 0) == 3
grid.erase_obstacle(1, 1);
// grid.component_size_at(0, 0) == 7
```

## アルゴリズム

障害物がある行とその上下 1 行を個別に管理する。それ以外の連続した行は全幅の長方形にまとめる。個別の行は、その行と上下 1 行にある障害物の列 $c$ と $c+1$ で区切る。

各空き区間と長方形を頂点にし、マス数を重みとする。横に接する空き区間を結び、上下に隣接する個別の行は両方が空いている連続区間の先頭列で結ぶ。全幅の長方形に接する行はその境界に障害物がないため、列 $0$ で結べばよい。圧縮グラフの成分の重みの和が元のグリッドの成分サイズになる。

更新では高々 3 行の区切りと、隣接する全幅の長方形が分割・併合される。更新の前後で個別に管理される行同士では、縦辺の有無が変わる候補は更新した列とその次の列である。定数個の頂点と辺を付け替え、重み付きの `OnlineDynamicConnectivity` で成分のマス数を管理する。

## 計算量

障害物数の上限を $M$、初期障害物座標の個数を $K$ とする。

| 操作 | 時間計算量 |
| --- | --- |
| 構築 | 償却 $O((K+1)\log^2(M+2))$ |
| 障害物を追加・削除 | 償却 $O(\log^2(M+2))$ |
| 成分サイズの問い合わせ | 償却 $O(\log(M+2))$ |

圧縮グラフの頂点数と辺数は $O(M+1)$。動的連結性の管理を含む空間計算量は $O((M+1)\log(M+2))$。

## 注意点

- 行数と列数は正でなければならない。グリッド外の座標への更新や障害物数の上限を超える追加は `std::runtime_error` を送出する。
- 座標は 0-indexed で、`{行, 列}` の順で指定する。初期障害物の同じ座標は一つとして数える。
- `max_obstacles` は 0 以上で、内部の頂点・ノード番号が `int` に収まる範囲で指定する。範囲外なら `std::runtime_error` を送出する。
