---
title: Minimize Maximum Partition Sum (最大区間和最小化) [SEQPAR]
documentation_of: ../../../../../src/algorithm/other/dynamic_programming/interval_partition/minimize_maximum_partition_sum.hpp
---

整数列を順序を保ったままちょうど $k$ 個の空でない連続区間に分割し、区間の和の最大値を最小化する。負の数を含む列にも対応する。答えを二分探索し、区間和を指定した上限以下にできるかを判定する。

## API

```cpp
long long minimize_maximum_partition_sum(
    const std::vector<long long>& values,
    std::size_t partition_count
)
```

## 引数・戻り値

- `values`: 分割する整数列。負の数を含んでよい。
- `partition_count`: 作る空でない連続区間の個数 $k$。
- 戻り値: 順序を保ってちょうど $k$ 個の区間に分割したときの、区間の和の最大値としてありうる最小値。分割位置は返さない。

## 判定方法

- 全要素が非負なら、上限を超えない範囲で各区間をできるだけ長く取ると、区間数が最小になる。区間数が $k$ 以下なら、さらに分割しても和は増えないのでちょうど $k$ 個にできる。
- 全要素が非正なら、和が上限以下になった時点で区切る。早く区切るほど次の区間に使える非正の要素が増えるため、区間数を最大化できる。$k$ 個できた時点で残りを最後の区間に含めればよい。
- 正負が混在する場合は、接頭辞ごとに可能な区間数の最小値と最大値を Fenwick 木で管理する。累積和 $s_i$ と上限 $B$ に対して、直前の分割位置 $j$ は $s_j \ge s_i-B$ を満たす必要がある。累積和の順位は一度だけ求める。$s_i$ の昇順に見ると $s_i-B$ も単調に増えるので、各判定で検索範囲の左端をまとめて求められる。

## API別の時間計算量・空間計算量

$N$ を `values.size()`、$v_i$ を `values[i]` として $W=2+\sum_i \lvert v_i \rvert$ とする。

| API・場合 | 時間計算量 | 空間計算量（追加領域） |
| --- | --- | --- |
| `partition_count == 1` または `partition_count == N` | $O(N)$ | $O(1)$ |
| 全要素が非負または全要素が非正 | $O(N\log W)$ | $O(1)$ |
| `minimize_maximum_partition_sum`（正負混在） | $O(N\log N\log W)$ | $O(N)$ |

## 注意点

- `values` は空でなく、`1 <= partition_count <= values.size()` でなければならない。違反時は `std::invalid_argument` を送出する。
- 各区間は空でなく、全要素をちょうど 1 回ずつ含む。
- 答えが `long long` で表現できない場合は `std::overflow_error` を送出する。中間の和は `__int128` で計算する。
