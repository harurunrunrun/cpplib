---
title: Convolution Modulo 2^64 (2の64乗を法とする畳み込み) [convolution_mod_2_64]
documentation_of: ../../../../src/algorithm/fft/transform/convolution_mod_2_64.hpp
---

`std::uint64_t` の列を、法 $2^{64}$ で畳み込む。

## 対応上限

```cpp
inline constexpr std::size_t convolution_mod_2_64_max_input_size = 524288;
```

各入力列について動作を保証する最大長である。

## 畳み込み

```cpp
std::vector<std::uint64_t> convolution_mod_2_64(
    const std::vector<std::uint64_t>& first,
    const std::vector<std::uint64_t>& second
);
```

$c_k=\sum_{i+j=k}\mathtt{first}[i]\,\mathtt{second}[j]\pmod{2^{64}}$ を返す。入力の最大値と非零要素数から整数係数の上限を求め、その上限を積が超えるまで NTT 素数 $998244353, 1004535809, 985661441, 943718401, 935329793$ を順に使う。整数係数を CRT で一意に復元し、下位 64 ビットを返す。

積の数が少ない場合は `std::uint64_t` の加算と乗算で直接計算する。NTT では入力を Montgomery 表現に変換し、同じベクトルを両方の引数に渡した場合は変換結果を共有する。

## 計算量

| API | 時間計算量 | 空間計算量（戻り値を含む） |
| --- | --- | --- |
| `convolution_mod_2_64(first, second)` | $O(Z\log Z)$ | $O(Z)$ |

$Z$ は `first.size() + second.size() - 1` 以上の最小の 2 の冪である。NTT を使う場合、係数の上限に応じて 1 から 5 組の変換を行う。

## 注意点

- いずれかの入力が空なら空列を返す。
- 入力長が上限を超えると `std::length_error` を送出する。
- 復元時の加減乗算のラップアラウンドには、`std::uint64_t` の規格で定められた剰余演算を使う。
- 5 法の積は、両入力長が上限以下であるときの整数係数の最大値を超える。
