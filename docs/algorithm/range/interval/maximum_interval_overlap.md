---
title: Maximum Interval Overlap (区間最大重複数) [BYTESE2]
documentation_of: ../../../../src/algorithm/range/interval/maximum_interval_overlap.hpp
---

開始点と終了点を別々に昇順に並べ、同じ点を同時に含む区間数の最大値を求める。端点が等しいときの重複判定を、半開区間と閉区間から選べる。

## API

```cpp
enum class IntervalEndpointPolicy {
    half_open,
    closed,
};
```

- `half_open`: 各入力を $[\mathtt{left},\mathtt{right})$ と扱う。$\mathtt{left}=\mathtt{right}$ の空区間はどの点も含まない。
- `closed`: 各入力を $[\mathtt{left},\mathtt{right}]$ と扱う。$\mathtt{left}=\mathtt{right}$ の一点区間もその点を含む。

```cpp
template<class T>
int maximum_interval_overlap(
    const vector<pair<T, T>>& intervals,
    IntervalEndpointPolicy endpoint_policy = IntervalEndpointPolicy::half_open
)
```

指定した端点規則のもとで、ある 1 点を同時に含む区間の数の最大値を返す。入力が空、または半開の空区間だけなら $0$ を返す。

半開の空区間を除き、開始点を昇順に処理する。使用済みの枠のうち、最も早く終了する枠を再利用できれば、終了点の列を 1 つ進める。再利用できなければ、その開始点ではすべての枠が埋まっているので必要な枠数が 1 つ増える。最終的な枠数が最大重複数となる。

## 時間計算量・空間計算量

$N$ を `intervals.size()` とする。

| API | 時間計算量 | 空間計算量 |
| --- | --- | --- |
| `maximum_interval_overlap(intervals, endpoint_policy)` | $O(N\log(N+1))$ | $O(N)$ |

## 注意点

- 各区間は `left <= right` でなければならない。逆転した区間、または定義されていない `endpoint_policy` では `runtime_error` を送出する。
- `T` はコピーと `operator<` が可能な型とする。座標の減算や番兵値は使用しない。
- 終了点と次の開始点が等しい場合、半開区間では枠を再利用でき、閉区間では再利用できない。
