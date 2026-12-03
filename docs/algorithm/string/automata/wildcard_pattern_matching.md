---
title: Wildcard Pattern Matching (ワイルドカードパターンマッチング) [wildcard_pattern_matching]
documentation_of: ../../../../src/algorithm/string/automata/wildcard_pattern_matching.hpp
---

文字列 `text` の各位置について、`pattern` がワイルドカードを考慮して一致するかを求める。
デフォルトのワイルドカードは `'*'` であり、`text` 側と `pattern` 側のどちらに現れても任意の 1 文字と一致する。

使用されるバイトに連番 $a,b$ を割り当て、ワイルドカードを 0 に写す。1 組の文字の不一致量 $ab(a-b)^2$ の総和を3項に分け、周波数領域で加減算する。ワイルドカード以外のバイトが2種類の場合は、それぞれのバイトを $1$ と $-1$ に写し、有効な文字のマスクの積と符号の積の差を使う。Montgomery 表現の NTT と、必要な係数を取り出せる長さの巡回畳み込みで計算する。

## `wildcard_pattern_matching`

```cpp
std::vector<bool> result = wildcard_pattern_matching(text, pattern);
std::vector<bool> result = wildcard_pattern_matching(text, pattern, wildcard);
```

`result[i]` は、`text.substr(i, pattern.size())` と `pattern` が一致するとき `true` になる。
`pattern` が `text` より長ければ空の `std::vector` を、`pattern` が空なら `text.size() + 1` 個の `true` を返す。
`pattern` または `text` がすべてワイルドカードなら畳み込みを省略する。
パターン長、照合位置数、パターン中のワイルドカード以外の文字数のいずれかが32以下のときは直接照合できる。どちらの列にもワイルドカードがない場合は KMP 法も使う。

## 完全性

最初の法 $998244353$ で不一致の位置を除く。不一致量の上限がこの法より小さい場合は、その時点で結果を確定する。残った候補が少なければ直接照合し、そうでなければ法 $469762049$ でも検査する。不一致量の上限は2つの法の積より小さいため、両方の剰余が0なら整数としても0である。
不一致量を作る積和はビット反転順のスペクトルで計算し、最後にまとめて逆変換する。

## 時間計算量・空間計算量

$N$ を `text` の長さ、$M$ を `pattern` の長さとする。

| API | 時間計算量 | 空間計算量（追加領域） |
| --- | --- | --- |
| `wildcard_pattern_matching` | $O(N\log N)$ | $O(N)$ |

全ワイルドカード、直接照合への切り替え、ワイルドカードを含まない場合の時間は $O(N+M)$ である。

## 注意点

- 空のパターンや全ワイルドカードなどの早期終了に該当しない入力では、`text` の長さが $2^{23}$ を超えると `std::length_error` を送出する。NTT 長は `text` の長さ以上で最小の2のべきとする。
- 文字はバイトとして扱う。返す添字は 0-indexed である。
