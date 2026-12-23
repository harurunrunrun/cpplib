---
title: Offline Interval Containment Count (オフライン区間包含個数)
documentation_of: ../../../../../src/algorithm/other/offline_query/range_count/offline_interval_containment_count.hpp
---

指定区間に含まれる区間の個数と、指定区間を含む区間の個数を求める。区間の追加と問い合わせは `solve()` でまとめて処理する。
登録済みの区間を $[a,b)$、指定区間を $[l,r)$ とする。

| 問い合わせ | 数える区間 | 条件 |
| --- | --- | --- |
| `count_contained_in(l, r)` | 指定区間に含まれる登録区間 | $l \le a$ かつ $b \le r$ |
| `count_containing(l, r)` | 指定区間を含む登録区間 | $a \le l$ かつ $r \le b$ |

## 使い方

```cpp
OfflineIntervalContainmentCount<> intervals;
intervals.add_initial_interval(1, 8);
intervals.add_initial_interval(2, 6);
intervals.add_initial_interval(3, 4);

auto i = intervals.count_contained_in(2, 6);  // [2, 6), [3, 4)
intervals.add_interval(0, 7);
auto j = intervals.count_containing(2, 6);    // [1, 8), [2, 6), [0, 7)

auto ans = intervals.solve();
// ans[i] == 2, ans[j] == 3
```

## API

`OfflineIntervalContainmentCount<Coordinate = long long>` の端点は `<` で比較する。

- `add_initial_interval(l, r)` は初期区間を追加する。登録済みの問い合わせにも反映される。
- `add_interval(l, r)` は区間を追加する。以後の問い合わせにのみ反映される。
- `count_contained_in(l, r)` と `count_containing(l, r)` は問い合わせを登録し、答えの添字を `std::size_t` で返す。添字は両方向で共通の 0 始まりの連番。
- `query_count() const` は登録した問い合わせの総数を返す。
- `solve() const` は答えを登録順の `std::vector<std::size_t>` で返す。登録内容は変わらず、繰り返し呼び出せる。

## 実装

各区間 $[a,b)$ を重み $1$ の点 $(a,b)$ として `OfflinePointAddRectangleSum` に登録する。
端点を座標圧縮し、以上の境界には `lower_bound`、以下の境界には `upper_bound` を使う。
端点に $1$ を加えずに等号を扱えるため、型の最大値も指定できる。

## 時間計算量

初期区間と追加区間の合計を $N$、問い合わせ数を $Q$ とする。

- 区間と問い合わせの登録は各回償却 $O(1)$、`query_count()` は $O(1)$。
- `solve()` は分割統治の場合に $O((N+Q)\log(N+Q+2)\log(N+2))$ 時間、$O(N+Q)$ 領域。
- 内部で 2 次元 Fenwick 木を使う場合は $O((N+Q)\log^2(N+2))$ 時間、$O(N\log(N+2)+Q)$ 領域。

## 注意点

- 同じ区間は両方向で数える。同一区間を複数回追加すると、その回数だけ数える。
- 長さ $0$ の区間にも表の端点条件を適用する。例えば $[2,2)$ は $[1,2)$ に含まれ、$[3,4)$ には含まれない。
- 追加・問い合わせのいずれも `r < l` の場合は `std::invalid_argument` を送出する。
