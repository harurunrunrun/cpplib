---
title: Linear Subset Sum (総和に比例する時間で解く部分和問題)
documentation_of: ../../../../../src/algorithm/other/dynamic_programming/resource/linear_subset_sum.hpp
---

非負整数列の各要素を高々 1 回選ぶ。すべての和について、先頭から何個の要素があればその和を初めて作れるかを求める。

## API

```cpp
std::vector<int> linear_subset_sum(const std::vector<int>& weights);
```

要素数を $n$、重みの総和を $S$ とする。長さ $S+1$ の配列 `first` を返す。

- `first[0] == 0`。空集合で和 $0$ を作れる。
- 和 $s$ を作れるとき、`first[s]` はその和を作れる最短の接頭辞の長さである。
- 和 $s$ を作れないとき、`first[s] == n + 1`。

したがって、先頭 $k$ 個だけで和 $s$ を作れるかは `first[s] <= k` で判定できる。

## 使用例と復元

```cpp
const std::vector<int> weights = {2, 3, 1};
const auto first = linear_subset_sum(weights);
// first = {0, 3, 1, 2, 3, 2, 3}

const int target = 4;
const int n = static_cast<int>(weights.size());
std::vector<int> indices;
if(0 <= target && static_cast<std::size_t>(target) < first.size() && first[target] <= n){
    for(int s = target; s > 0; ){
        const int i = first[s] - 1;
        indices.push_back(i);
        s -= weights[i];
    }
}
// indices = {2, 1}
```

和 $s>0$ を初めて作れる時点では、最後に追加した要素を必ず使う。その重みを引くと、残りの和はより短い接頭辞で作れる。これを繰り返すと、選んだ要素の 0 始まりの添字が降順に得られる。

## アルゴリズム

重み $0$ の要素は読み飛ばし、到達時刻には元の列での位置を使う。以下では正の重みだけを考える。

先頭 $i$ 個で作れる和の集合を $U_i$、今回初めて作れる和の集合を $D_i=U_i\setminus U_{i-1}$ とする。最初は $U_0=\{0\}$、$D_1=\{a_1\}$ である。

$i\ge 2$ では今回の重みを $a=a_i$、直前の重みを $b=a_{i-1}$、今回までの総和を $T$ とする。$D_i$ を公差 $b$ の極大な等差数列に分ける。各列の先頭 $x$ は $x\in D_i$ かつ $x-b\notin D_i$ を満たす。次の 2 通りを考える。

1. $x-b\in U_{i-1}$ の場合、もし $x-b\in U_{i-2}$ なら、直前の要素 $b$ を加えた時点で $x$ を作れたはずである。よって $x-b\in D_{i-1}$ となる。
2. $x-b\notin U_{i-1}$ の場合、先頭の条件から $x-b\notin U_i$ である。和 $x$ を作るどの選び方も、今回の要素 $a$ を使い、直前の要素 $b$ を使わない。補集合を取ると、和 $T-x$ を作るどの選び方も $a$ を使わず $b$ を使う。よって $T-x\in D_{i-1}$ となる。

したがって、各 $p\in D_{i-1}$ から $p+b$ と $T-p$ を調べれば、すべての先頭を候補に含められる。各候補から $b$ ずつ進み、$x$ が未到達で $x-a$ が今回の追加前に到達済みの間だけ、$x$ を記録する。既に記録した和に出会ったらそこで打ち切る。

## 時間計算量

各段階で調べる候補は高々 $2\lvert D_{i-1}\rvert$ 個で、和を新しく記録する回数は $\lvert D_i\rvert$ 回である。各和は一度しか記録されないため、全体で $O(n+S)$ 時間、重みがすべて正なら $O(S)$ 時間である。構築後の判定は $O(1)$、復元は選んだ要素数に比例する時間で行える。

## 空間計算量

返り値を含めて $O(S+1)$。

## 注意点

- 空列や重み $0$ のみの列に対しては `{0}` を返す。重みが等しい要素も別々に選べる。
- 負の重みには `std::invalid_argument`、$S$ が `int` の最大値を超える場合には `std::overflow_error`、$n+1$ が `int` に収まらない場合には `std::length_error` を送出する。
- 目標値が小さくても総和 $S$ までの表を確保する。調べる和の上限を小さく制限したい場合は `BitsetKnapsack` も利用できる。

## 参考

- Um_nik, [Integer Subset Sum in O(S)](https://codeforces.com/blog/entry/160077)
