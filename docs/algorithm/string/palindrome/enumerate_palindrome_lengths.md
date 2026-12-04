---
title: Enumerate Palindrome Lengths (回文長列挙) [enumerate_palindromes]
documentation_of: ../../../../src/algorithm/string/palindrome/enumerate_palindrome_lengths.hpp
---

文字の位置と文字の間の各中心について、その中心を持つ最長の回文部分文字列の長さを返す。

## enumerate_palindrome_lengths

```cpp
vector<int> enumerate_palindrome_lengths(const string& text)
```

長さ $N$ の文字列に対して、長さ $2N-1$ の列を返す。
`result[2 * i]` は文字 `i` を中心とする最長回文の長さ、
`result[2 * i + 1]` は文字 `i` と `i + 1` の間を中心とする最長回文の長さである。
空文字列には空の列を返す。
長い文字列が同じ文字だけからなる場合は、各中心から文字列の端までの距離で長さを決める。

## 時間計算量

$N$ を `text.size()` として $O(N)$。

## 空間計算量

Manacher 法で求めた半径を戻り値の領域に直接格納する。戻り値を含む空間は $O(N)$、追加の作業領域は $O(1)$。

## 注意点

- 添字は 0-indexed である。
- `text.size()` は `int` で表せる範囲とする。
- 奇数番目の要素は偶数（0 もありうる）、偶数番目の要素は奇数になる。
