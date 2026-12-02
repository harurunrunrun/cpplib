---
title: Offline Range Inversion Queries (区間転倒数のオフライン一括照会) [static_range_inversions_query]
documentation_of: ../../../../src/algorithm/range/offline_query/range_inversion_queries.hpp
---

各半開区間の転倒数をまとめて求める。

## API

```cpp
template<class T>
vector<long long> range_inversion_queries(
    const vector<T>& values, const vector<pair<int, int>>& ranges);
```

各半開区間 $[l, r)$ の転倒数を入力順に返す。転倒は $i<j$ かつ `values[i] > values[j]` を満たす組であり、等しい値の組は数えない。負の値、重複、空区間も許す。

短い区間は要素の組を直接数える。列が昇順または狭義の降順なら、各区間の転倒数は長さから求まる。

残りの問い合わせは Mo 法の順序に並べる。左右端の移動量が少なければ Fenwick 木で寄与を更新する。移動量が多ければ、端点の移動で増減する組を接頭辞ごとに連続した配列へまとめる。座標圧縮した値の頻度をブロックに分け、接頭辞を順に伸ばしながら個々の寄与を定数時間で数える。

## 時間計算量

$Q$ を問い合わせ数、$V$ を異なる値の数、$D$ を Mo 法の順序での左右端の移動量の合計とする。$Q>0$ では $O(N\log(N+1)+Q\log(Q+1)+\min(D\log(V+1),D+N\sqrt V))$ 時間、$O(N+Q)$ 空間。$D$ は $O(N\sqrt Q+Q)$ に収まる。$Q=0$ のときは $O(1)$ 時間。

## 注意点

- 各範囲は `0 <= l <= r <= N` でなければならない。違反時は `out_of_range` を送出する。
- すべての問い合わせを事前に受け取るオフライン処理である。
- 転倒数が `long long` に収まらなければならない。
