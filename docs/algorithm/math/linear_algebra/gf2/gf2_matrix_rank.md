---
title: GF2 Matrix Rank (二元体行列の階数) [matrix_rank_mod_2]
documentation_of: ../../../../../src/algorithm/math/linear_algebra/gf2/gf2_matrix_rank.hpp
---

`0` と `1` の文字列で与えた行列の $\mathbb{F}_2$ 上の階数を求める。

## `gf2_matrix_rank`

```cpp
size_t gf2_matrix_rank(
    const vector<string>& matrix,
    size_t column_count
)
```

`matrix` の各要素を行列の各行として、列数を明示して階数を返す。行数が 0 の場合も `column_count` を指定できる。

```cpp
size_t gf2_matrix_rank(const vector<string>& matrix)
```

列数を先頭行の長さから求める。行数が 0 なら列数 0 として扱う。

## 時間計算量

行数を $R$、列数を $C$、階数を $K$、1 行あたりの 64 bit 語数を $W=\lceil C/64\rceil$ として $O(RC+RKW)$。消去では近い列のピボット行を最大 6 本まとめ、必要な組み合わせを表から参照する。

## 空間計算量

bit 列に詰めた行列と、ピボット行を組み合わせる作業領域を含めて $O(RW+R)$。

## 注意点

- 全行の長さは指定した列数と等しく、各文字は `0` または `1` でなければならない。違反時は `invalid_argument` を送出する。
- 入力行列は変更しない。
