---
title: Delaunay Triangulation from Points (点列の Delaunay 三角形分割)
documentation_of: ../../../../../../src/algorithm/geometry/2d/result/point_set/delaunay_triangulation_points.hpp
---

2 次元の点列に対する Delaunay 三角形分割を構築する。

## API

```cpp
DelaunayTriangulationResult delaunay_triangulation(
    const std::vector<Point>& points
);
```

重複点を 1 つの site にまとめてから分割統治法で三角形分割を構築する。各無向辺の両方向に添字を付け、面の境界を連続した配列から復元する。返り値 `DelaunayTriangulationResult` のメンバは次のとおり。添字はすべて入力列の添字である。

- `triangles`: 三角形の頂点添字の組。各組は最小の添字が先頭に来るように回転してあり、全体はソート済みである。4 点以上が共円な場合、その部分をどう三角形分割するかは未規定である（どの分割も Delaunay 条件を満たす）。
- `edges`: 無向辺 `(first, second)`（`first < second`）のソート済み列。
- `representative`: 各入力点が属する site の代表添字。
- `sites`: 各 site の代表添字の列。代表は同じ site に属する点のうち最小の添字である。

## 時間計算量

入力点数を $N$ とする。

| API | 時間計算量 | 空間計算量（返り値を含む） |
| --- | --- | --- |
| `delaunay_triangulation(points)` | $O(N \log N)$ | $O(N)$ |

## 注意点

- 座標は有限でなければならず、NaN または無限大を含むと `std::invalid_argument` を送出する。
- 外接円判定がオーバーフローしないよう、座標の絶対値が $(\texttt{LDBL_MAX} / 256)^{1/4}$ を超える場合は `std::overflow_error` を送出する。
- 点が 0 個、または site が 1 種類しかない場合、辺と三角形は空になる。
- すべての site が（与えられた座標のもとで厳密に）一直線上にある場合は、座標順で隣接する site 間の辺だけを返す。
- 重複判定にはライブラリ共通の許容誤差を用いる。
- 向きの判定と外接円判定は、浮動小数点での評価が誤差の範囲内に収まるときだけ厳密演算で符号を求める。このため、ほぼ共円・ほぼ共線な入力でも、与えられた座標そのものに対する Delaunay 三角形分割を返す。ほぼ一直線上に並ぶ 3 点からは非常に細い三角形ができうる。

## 使用例

```cpp
std::vector<Point> points{
    {0, 0}, {2, 0}, {0, 2}, {2, 2},
};
const DelaunayTriangulationResult result = delaunay_triangulation(points);
```
