---
title: Visible Overlaid Intervals Count (重ね塗り区間の可視数) [POSTERS]
documentation_of: ../../../../src/algorithm/range/interval/count_visible_overlaid_intervals.hpp
---

閉区間を入力順に上へ重ねて塗ったとき、少なくとも 1 点が見えている（後から重ねた区間に完全には覆われない）区間の個数を返す。

## API

### `count_visible_overlaid_intervals(closed_intervals)`

```cpp
template<class Coordinate, int MAX_ATOMS = -1>
int count_visible_overlaid_intervals(
    const vector<pair<Coordinate, Coordinate>>& closed_intervals
);
```

端点が逆順の区間は内部で入れ替えて扱う。空入力では $0$ を返す。

圧縮後の端点と端点間の開区間を原子セルとして、最後の区間から逆順に処理する。未被覆のセルを 1 つでも含む区間だけが見える。新しく覆った各セルから区間の右側にある最初の未被覆セル（なければ末尾の番兵）へリンクを張る。探索時に経路を圧縮し、すでに覆われた部分を飛ばす。

`MAX_ATOMS` を省略すると、リンクの格納に実行時サイズの `std::vector` を使う。指定すると固定長配列を使う。

```cpp
auto count = count_visible_overlaid_intervals(intervals);
auto fixed = count_visible_overlaid_intervals<Coordinate, 400000>(intervals);
```

## 時間計算量

区間数を $N$ として $O(N\log N)$。各セルを新たに覆うのは高々 1 回で、経路圧縮付きの探索は合計 $O(N\log N)$ 回の操作で済む。固定長版では別途、配列の初期化に $O(\texttt{MAX_ATOMS})$ 時間かかる。

## 空間計算量

可変長版は $O(N)$、固定長版は $O(\texttt{MAX_ATOMS}+N)$。

## 注意点

- 相異なる端点の数を $M$ として、各端点と隣接する端点の間の開区間を別々の原子セルとして扱う（計 $2M-1$ 個）。
- 固定長版では $2M-1\le\texttt{MAX_ATOMS}$ でなければならない。
- 区間数が `INT_MAX / 4` を超えると `std::length_error` を送出する。
- `Coordinate` は全順序と等値比較を持たなければならない。
