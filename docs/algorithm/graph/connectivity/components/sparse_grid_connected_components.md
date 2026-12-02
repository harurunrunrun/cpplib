---
title: Sparse Grid Connected Components (疎なグリッドの連結成分)
documentation_of: ../../../../../src/algorithm/graph/connectivity/components/sparse_grid_connected_components.hpp
---

縦 $H$、横 $W$ のグリッドと障害物の座標から、上下左右に移動できる空きマスの連結成分を求める。各成分を長方形の集合として表すため、$H,W$ が $10^9$ 程度でも障害物が少なければ処理できる。

## API

```cpp
SparseGridConnectedComponents(
    int height, int width, std::vector<std::pair<int, int>> obstacles
);
long long component_size_at(int row, int col) const;
```

`height` と `width` はグリッドの行数と列数である。`obstacles` には 0-indexed の障害物座標を `{行, 列}` の順で渡す。

- `rectangles` は `Rectangle` の配列で、空きマス全体を重なりのない長方形に分割する。各長方形は行区間 `[top, bottom)`、列区間 `[left, right)`、成分番号 `component_id` を持つ。`(top, left)` の昇順に並ぶ。
- `component_sizes[id]` は成分 `id` に含まれるマス数を `long long` で保持する。`component_sizes.size()` が成分数である。成分番号は 0 から始まり、その成分で最初に現れる長方形の順に付ける。

`component_size_at(row, col)` は、0-indexed の座標 `(row, col)` を含む成分のマス数を返す。指定した座標が障害物またはグリッドの外なら `0` を返す。

## 使用例

```cpp
SparseGridConnectedComponents grid(3, 3, {
    {1, 0}, {1, 1}, {1, 2}, {2, 2}
});
// grid.component_sizes == std::vector<long long>{3, 2}
// grid.component_size_at(2, 0) == 2
// grid.component_size_at(1, 0) == 0
```

中央の行がすべて障害物で埋まっているため、上の行の 3 マスと下の行の 2 マスは別の成分になる。

## アルゴリズム

障害物のある行は、空き列の連続区間ごとに高さ 1 の長方形に分ける。障害物のない行が連続する範囲は、全幅の長方形にまとめる。

同じ長方形の内部は連結である。上下に隣接する行の範囲では、2 つの長方形の列区間が重なる場合に限り、その間を 1 マスで移動できる。列区間の重なりを 2 ポインタで列挙して Union-Find で連結成分を作り、長方形の面積を成分ごとに合計する。

座標クエリでは、`(top, left)` が `(row, col)` 以下で最大の長方形を二分探索する。候補が指定マスを含む場合は、その成分のマス数を返す。

## 計算量

入力の障害物座標の個数を $N$ とする。障害物のある行が $K$ 行なら、長方形の個数は高々 $N+2K+1$ である。各列区間のリストを上下の境界で高々 2 回走査するため、グラフ構築と探索は $O(N+1)$ で終わる。

- 構築の時間計算量はソートを含めて $O((N+1)\log(N+2))$、空間計算量は $O(N+1)$。
- `component_size_at` は 1 クエリあたり時間 $O(\log(N+2))$、追加空間 $O(1)$。

## 注意点

- 行数と列数は正でなければならない。行数・列数が 0 以下の場合や、障害物座標がグリッドの外にある場合は `std::runtime_error` を送出する。
- 障害物の座標は順不同で渡せる。同じ座標を複数回渡しても、一つの障害物として扱う。
- 空きマスがない場合、`rectangles` と `component_sizes` はともに空になる。
- `component_size_at` を使う場合は、`rectangles` と `component_sizes` を構築時の状態に保つ。
