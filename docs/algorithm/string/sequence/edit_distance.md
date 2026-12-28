---
title: Edit Distance (編集距離) [DPL_1_E] [EDIST]
documentation_of: ../../../../src/algorithm/string/sequence/edit_distance.hpp
---

2 つの列の最小編集距離を求める。通常は DP を使う。バイト文字列でコストがすべて非負の場合、次の条件で計算を簡略化する。

- 置換コストが 0 なら、長さの差だけ挿入または削除するコストを返す。
- 各操作のコストが等しい場合、Myers 法の距離にそのコストを掛ける。
- 置換が削除と挿入の合計以上なら、置換を使わずに最適解を得られる。最長共通部分列を残し、残りの要素を削除・挿入する。

後者 2 つのビット並列法は、短い方の長さが 4 以上かつ長さの積が 256 以上の場合に使う。

## 関数

```cpp
template<class Sequence>
int edit_distance(const Sequence& a, const Sequence& b,
                  int insert_cost = 1, int erase_cost = 1, int replace_cost = 1)
```

列 `a` を `b` に変換する最小コストを返す。挿入は `b` の要素を 1 つ加え、削除は `a` の要素を
1 つ除き、置換は異なる要素 1 つを置き換える操作である。等しい要素どうしを対応させるコストは 0 である。
要素は `operator==` で比較する。

## 時間計算量・空間計算量

$N=\lvert a\rvert$、$M=\lvert b\rvert$ とする。
$P=\min(N,M)$、$Q=\max(N,M)$、$B=\lceil P/64\rceil$ とする。

| API | 時間計算量 | 空間計算量 |
| --- | --- | --- |
| バイト文字列で非負コストかつ置換が無料 | $O(1)$ | $O(1)$ |
| DP | $O(NM)$ | $O(M)$ |
| `std::string` または `std::string_view` でビット並列法を選んだ場合 | $O(P + QB)$ | $O(B)$ |

## 注意点

負のコストを含む場合は従来の DP を使う。計算途中や結果の `int` オーバーフローは検査しない。
