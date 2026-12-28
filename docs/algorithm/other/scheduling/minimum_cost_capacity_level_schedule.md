---
title: Minimum-Cost Capacity-Level Schedule (容量水準スケジュールの最小費用) [MKBUDGET]
documentation_of: ../../../../src/algorithm/other/scheduling/minimum_cost_capacity_level_schedule.hpp
---

期間ごとの最低容量を満たすように容量水準を選び、水準の増減費用と期間ごとの維持費用の総和を最小化する。

## minimum_cost_capacity_level_schedule

```cpp
long long minimum_cost_capacity_level_schedule(
    const vector<int>& minimum_required_levels,
    long long increase_cost_per_unit,
    long long level_cost_per_period,
    long long decrease_cost_per_unit
);
```

初期水準を $0$ とする。各期間の水準は `minimum_required_levels[period]` 以上であり、前期間から 1 単位増やすごとに `increase_cost_per_unit`、減らすごとに `decrease_cost_per_unit`、その期間に水準を 1 維持するごとに `level_cost_per_period` を加算する。最終期間後に水準を $0$ へ戻す費用は加算しない。

## 計算方法

容量を 1 単位ずつ考える。初めて必要になるときに増加費用を払い、必要な各期間には維持費用を払う。
次に必要になるまでの空白期間では、その間ずっと維持する費用と、いったん減らして再び増やす費用の小さい方を加える。
最後の使用後だけは、残りの維持費用と減少費用だけを比較する。

高い水準で必要な期間は低い水準でも必ず必要になる。そのため、高い水準の空白期間に含まれる低い水準の空白はそれより長くならない。
同額なら維持を選ぶと、高い水準を維持する間は低い水準も維持され、各単位の最適な選択を同時に実現できる。

最低容量が下がるとき、不要になった水準の上端と空白の開始時刻をスタックに追加する。
再び上がるときには低い水準から取り出す。各期間に追加する区間と一部だけ使う区間はそれぞれ高々 1 個で、全部使った区間は再び処理しない。

## 時間計算量・空間計算量

$P$ を期間数、$L$ を `minimum_required_levels` の最大値とする。

| API | 時間計算量 | 空間計算量 |
| --- | --- | --- |
| `minimum_cost_capacity_level_schedule` | $O(P)$ | $O(1+\min(P,L))$ |

## 注意点

- 最低容量と 3 種類の単位費用は非負でなければならない。この前提により、最適水準を $L$ 以下に制限できる。
- 空の期間列には $0$ を返す。
- 前提違反では `runtime_error` を、結果が `long long` に収まらない場合は `overflow_error` を送出する（内部の費用計算には `__int128` を使う）。
