---
title: Offline Rectangle Add Point Get (オフライン長方形加算一点取得) [rectangle_add_point_get]
documentation_of: ../../../../../src/algorithm/other/offline_query/point_rectangle/offline_rectangle_add_point_get.hpp
---

長方形加算と一点取得からなる操作列を登録し、まとめて評価する。整数の座標と更新値の大きな入力では、`solve()` が操作列を時刻で分割し、長方形の左右の境界を走査して一次元 Fenwick 木に加算する。

## 初期長方形の登録

```cpp
void add_initial_rectangle(Coordinate x1, Coordinate y1,
                           Coordinate x2, Coordinate y2,
                           const T& value)
```

すべての操作より前に、半開長方形 $[x_1,x_2)\times[y_1,y_2)$ へ `value` を加える更新を登録する。各軸の端点が逆順なら入れ替えて扱い、空の長方形では何も加えない。

## 長方形加算

```cpp
void add_rectangle(Coordinate x1, Coordinate y1,
                   Coordinate x2, Coordinate y2,
                   const T& value)
```

この呼出し位置で行う長方形加算を操作列へ登録する。端点の扱いは `add_initial_rectangle` と同じである。

## 一点取得の登録

```cpp
size_t get_point(Coordinate x, Coordinate y)
```

その時点までの更新値の点 $(x,y)$ における総和を取得する操作を登録し、`solve()` の返り値における添字を返す。取得する点を事前に登録する必要はない。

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

$R$ を初期更新と通常更新の総数、$Q$ を取得数とする。

| API | 時間計算量 |
| --- | --- |
| `add_initial_rectangle(...)` | 償却 $O(1)$ |
| `add_rectangle(...)` | 償却 $O(1)$ |
| `get_point(x,y)` | 償却 $O(1)$ |
| `query_count()` | $O(1)$ |
| `solve()`（時刻の分割と走査） | $O((R+Q)\log(R+Q+1)\log(Q+1))$ |
| `solve()`（二次元 Fenwick 木） | $O((R+Q)\log^2(R+1))$ |

保持領域は $O(R+Q)$。`solve()` の追加領域は走査で $O(R+Q)$、二次元 Fenwick 木で $O(R\log(R+1)+Q)$。

## 注意点

- `get_point` はその場で値を計算せず、取得を操作列へ登録する。
- 初期長方形は登録順に関係なく、すべて通常操作より前に適用される。
- `T` は零初期化、加算、減算、単項マイナスを提供しなければならない。
