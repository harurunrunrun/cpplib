---
title: Edit Distance (編集距離) [DPL_1_E] [EDIST]
documentation_of: ../../../../src/algorithm/string/sequence/edit_distance.hpp
---

2 つの列の最小編集距離を求める。重み付きの編集距離は DP を使う。すべての操作のコストが1のバイト文字列では、入力サイズに応じて Myers のビット並列法を使う。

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
| DP | $O(NM)$ | $O(M)$ |
| `std::string` または `std::string_view` でビット並列法を選んだ場合 | $O(P + QB)$ | $O(B)$ |

## 注意点

コストの非負性や、結果の `int` オーバーフローは検査しない。
