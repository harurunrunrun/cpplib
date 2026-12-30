---
title: Flow-Shop Scheduling (フローショップスケジューリング)
documentation_of: ../../../src/approximate/scheduling/flow_shop.hpp
---

`processing_time[job][machine]` で表す順列フローショップを扱う。ジョブ数を $N$、機械数を $M$ とする。

## `flow_shop_makespan`

```cpp
Time value = flow_shop_makespan(processing_time, order);
```

重複のないジョブ列 `order` を全機械で同じ順に処理したときの makespan（最大完了時刻）を返す。一部のジョブだけの列も受け付ける。
列の長さを $K$ とすると、入力行列の検査を含めて時間計算量は $O(NM + KM)$、追加空間計算量は $O(N + M)$。

## `johnson_two_machine_order`

```cpp
auto order = johnson_two_machine_order(first_machine, second_machine);
```

2 機械フローショップの最適な順序を Johnson 法で返す。同値ならジョブ番号順である。
時間計算量は $O(N \log N)$、追加空間計算量は $O(N)$。

## `neh_flow_shop_order`

```cpp
auto order = neh_flow_shop_order(processing_time);
```

総処理時間の降順にジョブを取り出し、現在の列のすべての位置へ試しに挿入して、makespan が最小となる位置を選ぶ NEH ヒューリスティックである。同値なら前の位置を選ぶ。

- `std::is_integral_v<Time>` が真のときは、Taillard の高速化を用いる。挿入位置より前の完了時刻と、後ろのジョブ列の各機械からの最長経路長を使い、各候補を $O(M)$ 時間で評価する。全体の時間計算量は $O(N^2 M)$、追加空間計算量は $O(NM)$。機械が 1 台ならすべての挿入位置が同値になるため、安定ソート後の列を反転して $O(N\log N)$ 時間で返す。
- 浮動小数点型など、それ以外の型では加算順序を保つため、挿入位置から先を順に計算する。時間計算量は $O(N^3 M)$、追加空間計算量は $O(N + M)$。
- 機械がない場合はすべての挿入位置が同値になるため、ジョブ番号の降順を $O(N)$ 時間、$O(N)$ 追加空間で返す。

## 注意点

- 長方形でない行列、負の処理時間、不正なジョブ列、2 機械入力の長さの不一致に対しては `std::invalid_argument` を送出する。
- 時刻の加算結果は `Time` に収まらなければならない。
