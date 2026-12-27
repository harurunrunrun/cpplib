---
title: Maximum Downward Grid Path Sum (下向き格子経路の最大和) [BYTESM2]
documentation_of: ../../../../../src/algorithm/other/dynamic_programming/profile_grid/maximum_downward_grid_path_sum.hpp
---

数値の格子の最上段から最下段まで進む経路について、通るマスの値の和の最大値を求める。

## `maximum_downward_grid_path_sum`

```cpp
long long maximum_downward_grid_path_sum(
    const std::vector<std::vector<int>>& grid
);
```

各行から、次の行の同じ列・左隣の列・右隣の列のいずれかに移動できる。
出発する最上段のマスと、到着する最下段のマスは自由に選べる。

幅が 2 以下なら各行の最大値を足せばよい。それ以外では、各列に到達する最大和を 1 行分だけ保持する。
隣り合う 2 列は直前の行の 2 マスを移動元として共有するため、共通の最大値を 1 回だけ求める。
上書きする前に次の組で使う値を保存し、左から順に更新する。

## API別の時間計算量・空間計算量

| API | 時間計算量 | 空間計算量 |
| --- | --- | --- |
| `maximum_downward_grid_path_sum` | $O(HW)$ | $O(W)$ |

## 注意点

- 空の格子、または幅 $0$ の格子では $0$ を返す。
- 行の長さが一致しない場合は `std::runtime_error` を送出する。
- 和は `long long` で計算し、オーバーフローは検査しない。
