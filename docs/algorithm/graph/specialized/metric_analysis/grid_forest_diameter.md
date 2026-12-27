---
title: Grid Forest Diameter (格子森の直径) [LABYR1]
documentation_of: ../../../../../src/algorithm/graph/specialized/metric_analysis/grid_forest_diameter.hpp
---

4 近傍の格子で、通行可能なマスが作る森の各連結成分の直径を求め、その最大値を返す。探索キューは各成分と2回の探索で再利用する。

## API

### `grid_forest_diameter`

```cpp
int grid_forest_diameter(
    const std::vector<std::string>& grid,
    char traversable_cell = '.',
    char blocked_cell = '#'
);
```

`traversable_cell` のマスどうしを上下左右に接続した無向グラフを考え、その連結成分の直径の最大値を辺数で返す。通行可能なマスが存在しない場合は $0$ を返す。`blocked_cell` のマスは頂点に含めない。

各連結成分の最初の幅優先探索で、辺数が頂点数よりちょうど 1 少ないことを検査する。最後にキューに入ったマスは始点から最も遠いマスの 1 つである。このマスから再度幅優先探索を行い、到達する最大の深さを直径とする。孤立したマスの直径は 0 なので、2 回目の探索は省く。

探索済みかどうかは通行可否と合わせて 1 マス 1 バイトで記録し、深さはキューを距離ごとに区切って数える。

## 計算量

行数を $R$、列数を $C$ とする。

| API | 時間計算量 | 空間計算量 |
| --- | --- | --- |
| `grid_forest_diameter` | $O(RC)$ | $O(RC)$ |

## 注意点

- `grid` は長方形で、各マスは `traversable_cell` または `blocked_cell` でなければならない。
- 2 種類のマスの記号は互いに異なっていなければならない。
- 通行可能なマスが作る各連結成分は木でなければならない。
- 格子の形状・記号の前提違反や閉路の検出時には `invalid_argument` を、内部の添字を `int` で表せない大きさの格子には `length_error` を送出する。
