---
title: Minimum Binary Substring Mismatches (二進文字列の部分文字列最小不一致数) [ABC196_F]
documentation_of: ../../../../src/algorithm/string/automata/minimum_binary_substring_mismatches.hpp
---

二進文字列 `text` の長さ `pattern.size()` の各部分文字列と `pattern` との、不一致文字数の最小値を返す。
一般の場合は文字を $\pm 1$ に写し、逆順にしたパターンとの巡回畳み込みで「一致数 − 不一致数」を求める。
テキスト長を $N$、パターン長を $M$ とすると、必要なのは次数 $M-1$ から $N-1$ の係数だけである。
変換長が $N$ 以上なら、次数 $N+M-2$ 以下の項が折り返しても、その行き先は高々 $M-2$ なので、必要な係数には影響しない。

$M=1$ では文字を検索し、$2\le M\le 64$ では各窓とパターンの排他的論理和で 1 になったビットの個数を数える。
それより長い場合も、パターンが単一の文字の繰り返しなら窓内の不一致数を差分更新し、それ以外で窓が 64 個以下なら各窓を直接比較する。

## 関数

```cpp
int minimum_binary_substring_mismatches(
    const string& text,
    const string& pattern
)
```

`text.substr(left, pattern.size())` と `pattern` のハミング距離を、
`0 <= left <= text.size() - pattern.size()` の範囲で最小化した値を返す。
`pattern` が空なら 0 を返す。

## 時間計算量・空間計算量

$N=\lvert \mathrm{text}\rvert$、$M=\lvert \mathrm{pattern}\rvert$ とし、$Z$ を $N$ 以上の最小の 2 冪とする。

| 条件 | 時間計算量 | 空間計算量 |
| --- | --- | --- |
| $M\le 64$、単一文字の繰り返し、窓が 64 個以下のいずれか | $O(N)$ | $O(1)$ |
| その他 | $O(Z\log Z)$ | $O(Z)$ |

## 注意点

- `text` と `pattern` の各文字は `0` または `1` でなければならない。
- `pattern.size() <= text.size()` でなければならない。
- 空でない入力では $N+M-1\le 2^{23}$ でなければならない。
- 前提に違反すると `std::runtime_error` を送出する。
