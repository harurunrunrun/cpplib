---
title: Fast Polynomial Composition and Projection (高速合成・冪射影・逆関数)
documentation_of: ../../../../src/algorithm/math/polynomial/polynomial_composition_fast.hpp
---

素数 `MOD` を法とする `math::Polynomial<MOD>` を扱う。`MOD` と NTT の長さの条件は `montgomery_ntt.hpp` と同じである。

## API

| API | 結果 |
| --- | --- |
| `polynomial_compose_fast(f, g, n)` | $f(g(x)) \bmod x^n$。$g_0 \ne 0$ でもよい |
| `polynomial_power_projection(f, w, k, m)` | $i = 0, \ldots, m-1$ に対する $[x^k]\, w(x) f(x)^i$ |
| `polynomial_reversion_fast(f, n)` | $f(g(x)) \equiv x \pmod{x^n}$ となる $g$（逆関数） |

いずれも `math::` 名前空間の関数テンプレートである。

合成は、2 変数の母関数 $w(x)/(1 - y f(x))$ に対する Bostan–Mori 法を転置して求める。$g_0 \ne 0$ の場合は先に `outer` を $g_0$ だけ Taylor シフトする。逆関数は冪射影に Lagrange の反転公式を適用し、形式的冪級数の指数関数・対数関数で復元する。

定数の合成は Horner 法で評価する。内側が $c + ax^d$ の場合は、必要に応じて Taylor シフトした係数を等間隔に配置する。定数または単項式の冪射影と、$ax$ の逆関数も係数から直接得られる。

`polynomial_power_projection` で $f_0 \ne 0$ の場合も、最後に分母の逆元を掛けて正しい値を返す。重み付きの係数 $[x^K]\, w(x) g(x)^i$ を一括で列挙する用途や、外側の多項式を変えながら何度も合成する処理の双対としても使える。

## 時間計算量・空間計算量

入力の長さ・出力の長さ・射影の次数がいずれも $O(N)$ のとき、各操作の時間は $O(M(N) \log N) = O(N \log^2 N)$。合成の再帰の中間領域は $O(N \log N)$、冪射影は $O(N)$。中間の積には 2 変数の係数を 1 列に並べたものと、必要な区間だけを取り出す巡回 middle product を使う。
冪射影などの積では、第 1 変数の次数を偶数行・奇数行に分け、必要な偶奇の成分を周波数領域で組み立てる。分子と分母の射影には分母の変換を共有する。
合成の転置では、射影で取り出す行の偶奇に沿って相関を 2 本に分け、短い変換長で子の係数の NTT を共有する。再帰中に最大 $2^{24}$ 個の剰余を保持し、保持した分母の NTT を転置側の相関計算でも使う。
射影と転置ではスペクトルをビット反転順で保持し、その順序で位相係数と相関に必要な添字を計算する。

## 注意点

- `polynomial_reversion_fast(f, n)` は $f_0 = 0$、$f_1 \ne 0$、$n < \mathrm{MOD}$ を要求し、違反時は `std::invalid_argument` を送出する（$n = 0$ では空、$n = 1$ では $\lbrace 0 \rbrace$ を返す）。
- middle product の変換長が $\mathrm{MOD} - 1$ を割り切らない場合は `std::length_error` を送出する。
- GCC 13 / C++20 を想定する。
