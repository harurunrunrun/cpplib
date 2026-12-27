---
title: Cyclic Order-statistic Placement Permutation (巡回順序統計配置順列) [CTRICK]
documentation_of: ../../../../src/algorithm/other/sequence/cyclic_order_statistic_placement_permutation.hpp
---

空き位置を巡回しながら、空き位置の中での順位で配置先を選んで得られる順列を構築する。

## API

### `cyclic_order_statistic_placement_permutation(size)`

```cpp
template<int MAX_SIZE = -1>
vector<int> cyclic_order_statistic_placement_permutation(int size);
```

値 `value = 1, 2, ..., size` を順に配置する。順位を $0$ で初期化し、残りの空き位置数を `remaining` として、各回で `rank = (rank + value) % remaining` と更新し、0-indexed で `rank` 番目の空き位置へ `value` を置く。置いた後は `remaining` を 1 減らし、それが正なら `rank %= remaining` とする。戻り値は位置順に並べた配置結果である。

空き位置の個数を Fenwick 木に保持し、指定順位の位置の探索と削除を 1 回の走査で行う。削除直後の剰余計算は、次の値を加えた後の剰余計算とまとめて行える。
`MAX_SIZE` を指定すると入力長の上限を設定できる。作業領域はどちらも実際の入力長に応じて確保する。

```cpp
auto result = cyclic_order_statistic_placement_permutation(n);
auto fixed = cyclic_order_statistic_placement_permutation<100000>(n);
```

## 時間計算量・空間計算量

$N$ を `size` とする。

| API | 時間計算量 | 空間計算量 |
| --- | --- | --- |
| `cyclic_order_statistic_placement_permutation` | $O(N\log(N+1))$ | $O(N)$ |

## 注意点

- `0 <= size` かつ、上限を指定した場合は `size <= MAX_SIZE` でなければならない。違反時は `out_of_range` を送出する。
- `MAX_SIZE` を指定する場合は正でなければならない（`static_assert`）。
