---
title: Offline Point Add Rectangle Sum (オフライン点加算長方形和) [point_add_rectangle_sum]
documentation_of: ../../../../../src/algorithm/other/offline_query/point_rectangle/offline_point_add_rectangle_sum.hpp
---

点加算と長方形和の取得からなる操作列を登録し、まとめて評価する。`solve()` は操作を時刻で分割し、各分割で前半の更新が後半の取得に与える寄与を求める。取得範囲の左右端を $x$ 座標順に処理し、$y$ 座標の和を 1 次元 Fenwick 木で管理する。
異なる整数の $y$ 座標が多い場合は、座標の上位ビットごとに範囲表を作り、順位の二分探索を該当する範囲に絞る。

## 初期点の登録

```cpp
void add_initial_point(Coordinate x, Coordinate y, const T& value)
```

すべての操作より前に点 $(x,y)$ へ `value` を加える更新を登録する。同じ点を複数回登録してよい。

## 点加算

```cpp
void add_point(Coordinate x, Coordinate y, const T& value)
```

この呼出し位置で行う点加算を操作列へ登録する。

## 長方形和取得の登録

```cpp
size_t rectangle_sum(Coordinate x1, Coordinate y1,
                     Coordinate x2, Coordinate y2)
```

その時点までの点の重みについて、半開長方形 $[x_1,x_2)\times[y_1,y_2)$ 内の和を取得する操作を登録し、`solve()` の返り値における添字を返す。`x2 < x1` または `y2 < y1` なら `invalid_argument` を送出する。幅または高さが $0$ の長方形は許す。

## 評価

```cpp
vector<T> solve() const
```

初期更新を適用した後、登録順に更新・取得を処理し、取得結果を登録順に返す。複数回呼び出しても登録内容は変化しない。

## その他

```cpp
size_t query_count() const
```

登録済みの取得数を返す。

## 時間計算量

$P$ を初期更新と通常更新の総数、$Q$ を取得数とする。

| API | 時間計算量 |
| --- | --- |
| `add_initial_point(...)` | 償却 $O(1)$ |
| `add_point(...)` | 償却 $O(1)$ |
| `rectangle_sum(...)` | 償却 $O(1)$ |
| `query_count()` | $O(1)$ |
| `solve()`（分割統治） | $O((P+Q)\log(P+Q+2)\log(P+2))$ |
| `solve()`（2 次元 Fenwick 木） | $O((P+Q)\log^2(P+2))$ |

保持領域は $O(P+Q)$。`solve()` の追加領域は分割統治で $O(P+Q)$、2 次元 Fenwick 木で $O(P\log(P+2)+Q)$。更新点や異なる座標が少ない場合と `T` が浮動小数点型の場合は 2 次元 Fenwick 木で評価する。

## 注意点

- `rectangle_sum` はその場で値を計算せず、取得を操作列へ登録する。
- 初期点は登録順に関係なく、すべて通常操作より前に適用される。
- `T` は零初期化、加算、減算を提供しなければならない。符号付き整数では途中の和を符号なし整数で計算し、返す和が `T` に収まることを前提とする。
