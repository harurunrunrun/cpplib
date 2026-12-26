---
title: Shortest Uncommon Subsequence (最短非共通部分列) [MSTRING]
documentation_of: ../../../../src/algorithm/string/sequence/shortest_uncommon_subsequence.hpp
---

列 `source` の部分列であり、列 `forbidden` の部分列ではない、空でない列の最短の長さを返す。

## API

```cpp
template<class SourceSequence, class ForbiddenSequence>
int shortest_uncommon_subsequence_length(
    const SourceSequence& source,
    const ForbiddenSequence& forbidden
)
```

## 引数・戻り値

- `source`: 候補となる部分列を取り出す元の列。
- `forbidden`: 部分列になってはならない列。
- 戻り値: 条件を満たす空でない部分列の最短の長さ。存在しなければ `-1`。
  `source` が空なら `-1`、`source` が空でなく `forbidden` が空なら `1` を返す。

## 時間計算量・空間計算量

$N=\lvert \mathrm{source}\rvert$、$M=\lvert \mathrm{forbidden}\rvert$ とし、要素の比較を $O(1)$ とする。

| API | 時間計算量 | 空間計算量 |
| --- | --- | --- |
| `shortest_uncommon_subsequence_length(source, forbidden)` | $O((N+1)(M+1))$ | $O(M+1)$ |

まず `source` 全体が `forbidden` の部分列なら、どの部分列も条件を満たさないので `-1` を返す。この場合は線形時間で終了する。

それ以外では、両方の列の末尾から順に、各接尾辞の組に対する最短長を求める。現在の要素を選ぶ場合は、`forbidden` の接尾辞で最初に一致する位置を使う。同じ位置が最初の一致である間は、選ぶ場合の最短長を再利用できる。選ばない場合との最小値を 1 行の配列に上書きし、答えが 1 になれば終了する。

## 注意点

- 空列は答えの候補に含めない。
- 両方の列の長さは `int` に収まる必要がある。
- 両方の列は `size()`、0-indexed のランダムアクセス、要素間の `operator==` に対応する必要がある。
- 具体的な部分列は返さない。
