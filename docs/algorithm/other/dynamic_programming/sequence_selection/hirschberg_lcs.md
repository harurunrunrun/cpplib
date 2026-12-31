---
title: Hirschberg Algorithm (Hirschberg法)
documentation_of: ../../../../../src/algorithm/other/dynamic_programming/sequence_selection/hirschberg_lcs.hpp
---

最長共通部分列（LCS）を、DP 表全体を保持せずに分割統治（Hirschberg 法）で復元する。

## API

```cpp
template<class Value>
std::vector<Value> hirschberg_lcs(
    const std::vector<Value>& first,
    const std::vector<Value>& second
);
```

最長共通部分列を 1 つ返す。各再帰で `first` を半分に分け、前半と後半の LCS の長さの和を最大にする `second` の分割位置のうち最小のものを選ぶ。

## 実装

1 バイトが 8 ビットで `std::uint64_t` が使える環境では、1 バイトの整数型、または比較する両方の区間の値がすべて 0〜255 に収まる整数型に対してビット並列 DP を使う。各行で LCS の長さが直前の列から 1 増える位置をビットで表し、最後の行の累積和から分割位置ごとの長さを得る。後半の計算では両方の列を逆向きに読む。文字の種類が多い場合は、同時に照合用のマスクを保持する種類数を 48 以下に抑え、DP の行を引き継いで計算する。

行数が 32 未満または列数が 16 未満の部分問題や、上記以外の型・環境では通常の DP を使う。最適な長さが 0 または分割対象の `first` の区間長と等しい場合は、それ以上分割せずに復元できる。`second` の区間が 1 要素なら、分割位置の規則に従って `first` の区間で最後に一致する要素を返す。

## 時間計算量

`first` の長さを $N$、`second` の長さを $M$、LCS の長さを $L$ として $O(NM)$ 時間である。

## 空間計算量

各再帰段の作業列とビットマスクは合計 $O(M)$ で、子の再帰に入る前に解放する。再帰の深さは $O(\log N)$ で、作業領域は $O(M+\log N)$、戻り値を含めると $O(M+\log N+L)$。

## 注意点

- `Value` は等値比較とコピーが可能であることを前提とする。
- 作業列の長さは第 2 引数の長さに比例するので、短い方の列を第 2 引数にすると補助空間を減らせる。
- 長さは `int` で数える。
