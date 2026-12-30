---
title: Parenthesized Expression Extrema (括弧付け式の最大値・最小値) [LISA]
documentation_of: ../../../../../src/algorithm/other/dynamic_programming/interval_partition/parenthesized_expression_extrema.hpp
---

非負整数と `+`、`*` からなる式に括弧を自由に付けたときに得られる値の最小値と最大値を求める。

## ParenthesizedExpressionExtrema

```cpp
struct ParenthesizedExpressionExtrema {
    unsigned long long minimum;
    unsigned long long maximum;
};
```

## parenthesized_expression_extrema

```cpp
ParenthesizedExpressionExtrema parenthesized_expression_extrema(const std::string& expression);
```

全ての数が正なら、積を先にまとめると最小、和を先にまとめると最大になる。これは正整数について $a(b+c)\ge ab+c$、$(a+b)c\ge a+bc$ が成り立つためである。部分式の外側を足し算や掛け算で広げても値が減らないので、途中の計算結果の上限も全体の最大値で判定できる。

演算子が 1 種類なら、$0$ を含んでいても線形時間で評価できる。掛け算だけで $0$ を含む場合は、答えが $0$ でも途中でオーバーフローし得るため、$0$ に挟まれた部分や両端の連続した正整数の積も検査する。

$0$ と両方の演算子を含む場合は区間 DP を使う。左端を降順、分割位置を昇順に処理し、各分割について右端を連続して更新する。

## API別の時間計算量・空間計算量

$N$ は式に含まれる数の個数、$L$ は式の文字数である。

| 条件 | 時間計算量 | 空間計算量 |
| --- | --- | --- |
| 全ての数が正、または演算子が 1 種類以下 | $O(L)$ | $O(N)$ |
| その他 | $O(L+N^3)$ | $O(N^2)$ |

## 注意点

- 式は「数 演算子 数 … 数」の形でなければならず、空白や単項演算子は受理しない。
- 構文違反では `std::runtime_error` を送出する。数や途中の計算結果が `unsigned long long` に収まらない場合は `std::overflow_error` を送出する。
