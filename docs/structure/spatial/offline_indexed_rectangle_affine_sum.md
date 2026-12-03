---
title: Offline Indexed Rectangle Affine Sum (点 ID 付き長方形アフィン作用と和) [dynamic_point_set_rectangle_affine_rectangle_sum]
documentation_of: ../../../src/structure/spatial/offline_indexed_rectangle_affine_sum.hpp
---

全点の座標をコンストラクタ `OfflineIndexedRectangleAffineSum<T>(coordinates)` で先に登録し、
点の有効化・無効化、長方形内の有効な点へのアフィン作用、長方形内の和を処理する。
`coordinates` は `std::vector<std::pair<int64_t, int64_t>>` である。
点 ID は登録順の添字（0-indexed）で、各点は最初は無効である。同じ座標の点もそれぞれ独立に管理する。

## API

- `point_set(id, value)`: 点 `id` を有効化するか、既に有効なら現在値を `value` に置き換える。
- `point_erase(id)`: 点 `id` を無効化する。以前有効だった場合に `true` を返す。再び `point_set` すると有効化される。
- `rectangle_affine(l, d, r, u, a, b)`: 半開長方形 `[l, r) × [d, u)` 内の現在有効な点の値 `value` を `a * value + b` に置き換える。
- `rectangle_sum(l, d, r, u)` は半開長方形 `[l, r) × [d, u)` 内の現在有効な点の値の総和を返す。
- `size()`: 登録した点数を返す。

## 時間計算量

登録点数を $N$ とする。構築は `nth_element` の平均線形性のもとで $O(N\log N)$、
点の更新は $O(\log N)$、長方形への作用・和の取得は $O(\sqrt N)$ である。空間計算量は $O(N)$ である。

kd 木の葉ごとに最大 8 点を連続配置し、登録順の点 ID から点の位置と所属する葉を引く。
各節点は、内部節点なら子の位置、葉なら点の半開区間を同じ 2 個の添字で保持する。
点更新では、所属する葉までの経路に保留中の作用を反映してから点の状態を変える。
`Modint` と `FastModint` では点の値と有効な点数の差分を経路上の集約に加える。アフィン作用の積和は 64 ビットで計算し、剰余をまとめて取る。
和の取得時は、対象に含まれる有効な点の個数と総和を使って、保留中の作用を部分木ごとに反映する。

## 注意点

- 無効だった期間に行った作用は、その後に有効化した点には適用されない。
- 座標は負の値を含む `int64_t` である。長方形は `l <= r` かつ `d <= u` を要求し、逆順なら `invalid_argument` を送出する。
- `id` が `[0, size())` の範囲外なら `out_of_range` を送出する。
- `T` は整数からの構築と加算・乗算を提供し、中間結果を表現できる必要がある。
