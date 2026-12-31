---
title: DBSCAN / Mean Shift (密度ベースクラスタリング)
documentation_of: ../../../src/approximate/clustering/density_clustering.hpp
---

`approximate::clustering` 名前空間で、密な実数ベクトルに対する密度ベースのクラスタリングを提供する。全点の次元は正で等しく、座標は有限でなければならない。

## `DBSCANResult`

- `labels[i]`: 点 `i` のクラスタ番号。ノイズは `-1`。
- `cluster_count`: 見つかったクラスタの個数。

## `dbscan`

```cpp
auto result = dbscan(points, epsilon, minimum_points);
```

点自身を含む閉球（距離 `<= epsilon`）内に `minimum_points` 個以上の点がある点をコア点として DBSCAN を行う。点も近傍も添字順に調べるため結果は決定的で、クラスタ番号は最初のコア点を発見した順になる。複数のクラスタから到達できる境界点は最初に到達したクラスタに属する。空の点集合も受理する。

64 点以上では、座標の最小値と最大値から候補を除外できる最初の軸を選び、座標順に整列した添字列から各点の候補範囲を求める。差の丸めや異符号の座標のオーバーフローを考慮して範囲を広めに取り、候補は元の添字順に引数を渡して閉球内か判定する。適切な軸がない場合や候補範囲が広い場合は、後続の点を順に調べる。近傍リストは添字順になるよう両端に分けて登録し、クラスタの展開ではコア点だけを一度ずつキューに入れる。

点数を $n$、次元を $d$、各点の候補範囲の長さの合計を $K$（絞り込みなしでは $n^2$）、各点の近傍数の合計を $M$ とすると、時間計算量は $O(nd+n\log n+Kd)$、追加空間計算量は $O(n+M)$ である。最悪の場合はそれぞれ $O(n^2d)$、$O(n^2)$ となる。

## `MeanShiftResult`

- `modes`: 収束位置を `merge_radius` 以内で連結した成分ごとに併合したモード。
- `labels[i]`: 点 `i` のモード番号。
- `iterations[i]`: 点 `i` の軌道で実行した更新回数。

## `mean_shift`

```cpp
auto result = mean_shift(points, bandwidth, maximum_iterations = 100,
                         tolerance = 1e-9L, merge_radius = -1.0L);
```

一様カーネルを使い、各入力点から独立に mean shift を行う。移動距離が `tolerance` 以下になると停止する。`merge_radius` が負なら `tolerance` を使う。点数 $n$、次元 $d$、最大反復数 $I$ に対し、時間計算量は $O(In^2d+n^2d)$、追加空間計算量は $O(nd+n)$ である。

## 注意点

- 非有限値、負の `epsilon`・`tolerance`、`minimum_points == 0`、次元の不揃いでは `std::invalid_argument` を送出する。
- Mean Shift の `bandwidth` は正の有限値、`merge_radius` は有限値でなければならない。Mean Shift は空の点集合を受理せず、`std::invalid_argument` を送出する。
- 点数が `int` のクラスタ番号で表せない場合、DBSCAN は `std::length_error` を送出する。
