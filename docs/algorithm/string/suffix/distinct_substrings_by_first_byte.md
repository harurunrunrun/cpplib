---
title: Distinct Substrings by First Byte (先頭バイト別相異なる部分文字列数) [ADASTRNG]
documentation_of: ../../../../src/algorithm/string/suffix/distinct_substrings_by_first_byte.hpp
---

先頭のバイトごとに、空でない相異なる部分文字列の個数を集計する。

## API

~~~cpp
std::array<long long, 256>
distinct_substrings_by_first_byte(const std::string& text)
~~~

戻り値の添字 `byte` には、バイト `byte` で始まる空でない相異なる部分文字列の個数が入る。
空文字列では全要素が `0` になる。

## 時間計算量

$N$ を `text` の長さとする。

| API | 時間計算量 | 空間計算量 |
| --- | --- | --- |
| `distinct_substrings_by_first_byte(text)` | $O(N+256)$ | $O(N+256)$ |

suffix array 上の各接尾辞について、直前の接尾辞との LCP より長い接頭辞を数え、その先頭バイトの合計に加える。

## 注意点

- 文字は `unsigned char` に変換した $0$ 以上 $255$ 以下のバイト値で分類する。
- 入力長 $N$ は `(std::numeric_limits<int>::max() / 2) + 1` 以下でなければならない。
  超える場合は `std::length_error` を送出する。
- 戻り値には空文字列を含めない。
