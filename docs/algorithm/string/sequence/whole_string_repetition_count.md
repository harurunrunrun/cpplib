---
title: Whole String Repetition Count (文字列全体の反復回数) [FINDSR]
documentation_of: ../../../../src/algorithm/string/sequence/whole_string_repetition_count.hpp
---

列全体を同じ空でないブロックの反復として表すときの、最大の反復回数を返す。

## API

~~~cpp
template<class Sequence>
int whole_string_repetition_count(const Sequence& sequence)
~~~

`sequence = block + block + ... + block` と表せる最大のブロック数を返す。
空列では `0`、空でない非周期的な列では `1` を返す。

## 計算方法

現在のブロック長を $L$ とし、初期値を列の長さ $N$ とする。$N$ の素因数 $p$ ごとに、先頭 $L$ 要素を $L/p$ だけずらして重なる部分が全て等しいか調べる。等しければ同じブロックが $p$ 回並んでいるので、$L$ を $L/p$ に縮める。

列全体を表す最短の反復単位の長さを $D$ とする。列を $D$ だけ巡回シフトしても $L$ だけ巡回シフトしても変わらなければ、最大公約数だけ巡回シフトしても変わらない。$D$ の最小性から、この最大公約数は $D$ に等しく、$D$ は $L$ を割り切る。したがって比較が成功するのは $p$ が $L/D$ を割り切るときに限る。一度失敗した素因数は以後も取り除けない。最後に残る長さが $D$ で、答えは $N/D$ である。

試し割りには $O(\sqrt{N})$ 時間を使う。成功した比較の長さの合計は短縮した長さの合計なので $N$ 未満である。失敗は異なる素因数ごとに 1 回で、32 ビットの正の `int` では高々 9 回となる。より広い `int` でも線形時間を保つため、9 回失敗して未処理の素因数があれば `prefix_function` を使う。

## 時間計算量

$N$ を列の長さとする。

| API | 時間計算量 | 空間計算量 |
| --- | --- | --- |
| `whole_string_repetition_count(sequence)` | $O(N)$ | 通常 $O(1)$、`prefix_function` 使用時 $O(N)$ |

## 注意点

- `Sequence` は `prefix_function` が受理する型でなければならない。
- 要素の等値比較 1 回を $O(1)$ とする。
