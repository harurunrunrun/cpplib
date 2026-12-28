---
title: Permutation Reconstruction from Larger-Before Counts (前方大要素数からの順列復元) [ORDERS]
documentation_of: ../../../../src/algorithm/other/sequence/reconstruct_permutation_from_larger_before.hpp
---

各位置について「それより前にある、より大きな値の個数」が与えられたとき、$1$ から $N$ の順列を復元する。

## API

### `reconstruct_permutation_from_larger_before(larger_before)`

```cpp
template<int MAX_SIZE = -1>
vector<int> reconstruct_permutation_from_larger_before(
    const vector<unsigned int>& larger_before
);
```

有効な入力に対し、条件を満たす順列を返す。末尾から順に、残っている値のうち `larger_before[i]` 番目（0-indexed）に大きい値を位置 `i` に割り当てる。

残りの値を Fenwick 木で管理する。初期状態では全ての値が残っているため、各節点に担当区間の長さを直接格納する。
位置 $i$ では小さい方から $i-\mathtt{larger\_before}[i]$ 番目を探す。探索で飛ばさなかった区間は選択する値を含むため、その場で個数を 1 減らせる。
`MAX_SIZE` を指定すると入力長の上限を設定できる。作業領域はどちらも実際の入力長に応じて確保する。

```cpp
auto result = reconstruct_permutation_from_larger_before(larger_before);
auto fixed = reconstruct_permutation_from_larger_before<100000>(larger_before);
```

## 時間計算量

初期化は $O(N)$、各値の選択と削除は $O(\log(N+1))$、全体で $O(N\log(N+1))$。

## 空間計算量

$O(N)$。

## 注意点

- `MAX_SIZE` を非負に指定した場合は $N\le\texttt{MAX_SIZE}$ でなければならない。違反時は `runtime_error` を送出する。
- 条件を満たす順列が存在しない入力では `runtime_error` を送出する。
