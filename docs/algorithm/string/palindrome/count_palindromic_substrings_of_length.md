---
title: Count Fixed-Length Palindromic Substrings (固定長回文部分文字列の個数) [PLD]
documentation_of: ../../../../src/algorithm/string/palindrome/count_palindromic_substrings_of_length.hpp
---

指定した長さの回文部分文字列を、開始位置ごとに数える。

## API

```cpp
long long count_palindromic_substrings_of_length(
    const string& text,
    int length
)
```

## 引数・戻り値

- `text`: 回文部分文字列を数える文字列。
- `length`: 対象とする部分文字列の長さ。
- 戻り値: 長さ `length` の回文部分文字列の出現数。同じ内容でも開始位置が異なれば別々に数える。

## 時間計算量・空間計算量

$N$ を `text` の長さとする。

| API | 時間計算量 | 追加空間計算量 |
| --- | --- | --- |
| `count_palindromic_substrings_of_length(text, length)` | $O(N)$ | $O(N)$ |

長さ 1 なら文字列長を返す。長さ 2〜5 は両端から最大 2 組を比較する。開始位置の候補が 4 個以下の場合も、各候補を両端から直接調べる。

それ以外で文字列を 2 文字ずらして重なる部分が一致する場合、偶数位置同士と奇数位置同士の文字はそれぞれ等しい。このため奇数長の部分文字列はすべて回文となり、偶数長では先頭 2 文字が等しい場合に限りすべて回文となる。ここまでの処理に必要な追加空間は $O(1)$ である。

残りの場合は Manacher 法を用いる。長さ $K$ の部分文字列が収まる中心だけを調べ、半径が $K - \lfloor K / 2 \rfloor$ 以上のものを数える。

## 注意点

- `length <= 0` または `length > text.size()` なら `0` を返す。
- 文字の比較は大文字と小文字を区別する。
- 入力長は `int` に収まる必要がある。
- 戻り値は開始位置の個数であり、異なる内容の回文の種類数ではない。
