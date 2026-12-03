---
title: Blocked Large NTT Convolution (変換長の上限を超える畳み込み)
documentation_of: ../../../../src/algorithm/fft/transform/large_convolution_ntt.hpp
---

```cpp
template<int MOD>
std::vector<Modint<MOD>> large_convolution_ntt(
    const std::vector<Modint<MOD>>& a,
    const std::vector<Modint<MOD>>& b,
    std::size_t maximum_transform_size = (MOD - 1 を割り切る最大の 2 の冪)
);
```

出力長が素数体での最大 NTT 長を超える場合でも、通常の畳み込みを計算する。第 3 引数 `maximum_transform_size` には、デフォルト値より小さい 2 の冪も指定できる。`MOD` の条件は `montgomery_ntt.hpp` と同じである。

出力長が `maximum_transform_size` 以下か短い方の入力が 32 項以下なら `fast_convolution_ntt` を使う。

短い方の長さ $M$ が変換長上限 $L$ の半分以下なら、長い方を長さ $L-M+1$ のブロックに分ける。短い方を 1 回変換し、各ブロックとの畳み込みを順に出力へ重ねる。時間 $O(\lceil N/(L-M+1)\rceil L\log L)$、空間 $O(L+N+M)$ である。

出力長が $2L$ または $4L$ 以下の範囲では、入力の添字を 2 または 4 で割った剰余類に分け、変換回数を減らせる場合に長さ $L$ の変換を使う。入力と出力の剰余類ごとに 1 回ずつ変換し、周波数領域で剰余類間の積をまとめる。
周波数成分は前向き変換が返すビット反転順で保持する。剰余類間の積に必要な回転因子は、その周波数順に更新する。

## 時間計算量・空間計算量

$L = \texttt{maximum_transform_size}$ とする。一般の長さでは入力を長さ $L/2$ のブロックに分け、各ブロックを長さ $L$ で 1 回だけ変換する。ブロック番号の和が等しい積を周波数領域で足し合わせ、その和ごとに 1 回逆変換する。同じベクトルを両引数に渡す場合は変換結果を共有し、異なる 2 ブロックの組の積を 1 回求めて 2 倍する。

左右のブロック数を $A, B$、入力長を $N, M$ として、時間 $O((A+B) L \log L + ABL)$、空間 $O((A+B) L + N + M)$ である。対角線ごとの配列は 1 本ずつ使い回し、すべてを同時には保持しない。

各逆変換の正規化は、出力に加える係数を Montgomery 形式から戻す際に行う。

例えば、各入力が最大 $2^{24}$ 項の列を法 $998244353$（最大 NTT 長 $2^{23}$）で畳み込む問題に使える。小さい変換上限を指定すれば、同じ処理のブロック境界を小規模な愚直解と比較してテストできる。

## 注意点

- GCC 13 / C++20 を想定する。
- `maximum_transform_size` が 2 の冪でない、または `MOD - 1` を割り切らない場合は `std::invalid_argument` を送出する。
- どちらかの入力が空なら空列を返す。
