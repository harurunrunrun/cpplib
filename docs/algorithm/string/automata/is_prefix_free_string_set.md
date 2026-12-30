---
title: Prefix-Free String Set Test (接頭辞自由文字列集合判定) [PHONELST]
documentation_of: ../../../../src/algorithm/string/automata/is_prefix_free_string_set.hpp
---

文字列の列が接頭辞自由（どの 2 要素についても、一方が他方の接頭辞にならない）かを判定する。
同じ接頭辞を持つ文字列を次のバイトでグループに分ける。複数の文字列が残っているグループで文字列の終端に達したら、その文字列は他の文字列の接頭辞なので直ちに `false` を返す。単独になった文字列は以後の比較から除外する。

文字列数が 128 以下、または 1 バイトが 8 ビットでない環境では、辞書順にソートし、隣り合う要素だけを比較する。

## is_prefix_free_string_set

```cpp
bool is_prefix_free_string_set(
    const vector<string>& strings
);
```

## 引数

- `strings`: 判定する文字列の列。

## 戻り値

位置の異なる 2 要素で一方が他方の接頭辞になる組が存在せず、重複もなければ `true`、それ以外は `false` を返す。

## 時間計算量・空間計算量

要素数を $N$、全文字数を $S$、文字列の最大長を $L$ とする。

| API | 時間計算量 | 追加空間計算量 |
| --- | --- | --- |
| `is_prefix_free_string_set`（8 ビットのバイト） | $O(N+S)$ | $O(N)$ |
| `is_prefix_free_string_set`（その他） | $O(N(L+1)\log(N+1))$ | $O(N)$ |

## 注意点

- 入力の列と各文字列は変更しない。
- 空文字列は任意の文字列の接頭辞である。空文字列 1 個だけからなる列は接頭辞自由である。
- 同じ文字列が複数回現れる場合は `false` を返す。
