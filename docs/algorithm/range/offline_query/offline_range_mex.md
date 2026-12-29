---
title: Offline Range MEX (オフライン区間MEX)
documentation_of: ../../../../src/algorithm/range/offline_query/offline_range_mex.hpp
---

静的な列に対する区間 MEX クエリを、右端の昇順に処理する。各値の最終出現位置をセグメント木に保持し、その最小値で二分探索するため、永続版より空間が少ない。

## offline_range_mex

```cpp
vector<size_t> offline_range_mex(
    const vector<int64_t>& values,
    const vector<pair<size_t,size_t>>& ranges
)
```

各半開区間の答えを入力順に返す。空区間の答えは $0$ である。

## 計算方法

空区間を除き、右端ごとに問い合わせをまとめる。未回答の出力欄を同じ右端の次の問い合わせへのリンクとして使い、問い合わせの比較ソートを省く。左端の最小値から右端の最大値までを 1 回走査する。

最長の問い合わせ区間の長さを $L$ とする。どの区間の MEX も $L$ 以下なので、値 $0$ から $L-1$ までの最終出現位置だけを更新する。値 $L$ の葉は常に未出現として扱う。値 $0$ が区間に現れない場合は、木を下らずに $0$ を返す。

## 時間計算量

列の長さを $N$、問い合わせ数を $Q$ とする。空でない区間がなければ $L=0$ とする。

| API | 時間計算量 | 空間計算量 |
| --- | --- | --- |
| `offline_range_mex` | $O((N+Q)\log(L+2))$ | $O(N+Q)$ |

## 注意点

- `left > right` または `right > N` の区間では `out_of_range` を送出する。
- 負の値と $L$ 以上の値は MEX に影響しない。
