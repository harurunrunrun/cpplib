---
title: Minimum Exact Weight Cost with Item Limit (個数制限付き指定重量の最小費用) [ABA12C]
documentation_of: ../../../../../src/algorithm/other/dynamic_programming/resource/minimum_exact_weight_cost_with_item_limit.hpp
---

正の整数の重みをもつ品物を、個数の上限の範囲で重複を許して選び、指定した合計重みをちょうど作るための最小の費用を求める。合計重みを添字とする 1 次元の DP で計算する。

## `minimum_exact_weight_cost_with_item_limit`

```cpp
long long minimum_exact_weight_cost_with_item_limit(
    int target_weight,
    int maximum_item_count,
    const std::vector<long long>& cost_by_weight
);
```

`cost_by_weight[w-1]` は重み $w$ の品物 1 個の費用で、$-1$ はその重みの品物を使えないことを表す。同じ重みの品物は何度でも選べる。合計重み `target_weight` を高々 `maximum_item_count` 個の品物で作れない場合は $-1$ を返す。`target_weight == 0` なら $0$ を返す。

## 計算方法

使用可能な最小の重みを $m$ とする。個数上限が $\lfloor T/m\rfloor$ 以上なら、重みの昇順に更新するだけでよい。

それ以外では、品物を高々 $k$ 個使った場合の費用表から、高々 $2k$ 個の表を求める。
任意の選び方は各組が高々 $k$ 個の 2 組に分けられるので、合計重みを 2 分割して両方の費用の和の最小値を取る。
片方が空の場合は元の値を使い、正の重み同士の組は片方が合計の半分以下のものだけを調べる。
合計重みの降順に更新すると、参照先は更新前の値のままなので、同じ配列を使える。
奇数個の上限では最後に 1 個分を追加する。使用可能な重みの種類が少なく、1 個ずつ追加した方が安い範囲でも同じ更新を使う。

## API別の時間計算量・空間計算量

| API | 時間計算量 | 空間計算量 |
| --- | --- | --- |
| `minimum_exact_weight_cost_with_item_limit` | $O(W+T+\min(CTD,T^2\log(C+1)))$ | $O(T)$ |

## 注意点

- $T$ は `target_weight`、$K$ は `maximum_item_count`、$C=\min(K,T)$、$W$ は費用表の長さ、$D$ は $T$ 以下で使用可能な重みの種類数である。
- 個数制限が効かない場合の時間計算量は $O(W+T+TD)$ である。
- 目標の重みと個数の上限は非負、各費用は $-1$ または非負でなければならない。
- 前提に違反した場合、費用表の長さが `int` の範囲を超える場合、または答えが `long long` に収まらない場合は `std::runtime_error` を送出する。
