---
title: Memory-Bounded Heuristic Search (メモリ制限ヒューリスティック探索)
documentation_of: ../../../src/approximate/search/memory_bounded_heuristic_search.hpp
---

OPEN に保持する候補数へ明示的な上限を設ける A* 系探索を提供する。`neighbors(state)` は `pair<State, Cost>` の範囲、`goal(state)` は真偽値、`heuristic(state)` は非負の推定コストを返す。

## `simplified_memory_bounded_a_star_search`

```cpp
simplified_memory_bounded_a_star_search(
    start, goal, neighbors, heuristic, max_frontier_size,
    hash = {}, equal = {}
)
```

SMA* の優先規則を用いる。子の $f$ 値へ親のバックアップ値を伝播し、OPEN が `max_frontier_size` を超えると最大 $f$ の浅い候補を削除する。同じ $f$ なら深い候補を先に展開するため、限られた OPEN を深さ方向へ利用できる。

$f$ と深さがともに等しい場合、展開時も削除時も古い候補を優先する。したがって上限を超えたときは新しい候補が残る。削除対象が 3 件以上あり、ノードのムーブ代入が例外を送出しない場合、候補の添字を `std::nth_element` で分割し、残す候補を元の順で詰める。

1 回の展開直後の削除前の候補数を $K$、削除数を $R$ とする。候補の選別と移動は一括処理では平均 $O(K)$ 時間、逐次削除では $O(RK)$ 時間である。経路の破棄コストは別に数える。

展開回数を $X$、生成辺数を $A$、上限を $M$、最大経路長を $D$、削除前の最大候補数を $P$、重複抑制用に記録した状態数を $V_d$ とする。ノードのムーブ代入が例外を送出しない場合、古い候補の取り出しも含む全体の平均時間計算量は $O((X+A)M+AD)$。それ以外では逐次削除により $O(AP)$ が加わり得る。空間計算量は一時的な上限超過を含め $O(PD+V_d)$ である。

## `memory_bounded_a_star_search`

```cpp
memory_bounded_a_star_search(
    start, goal, neighbors, heuristic, max_frontier_size,
    hash = {}, equal = {}
)
```

$g+h$ が最小の候補を展開し、上限超過時は $g+h$ が最大の候補を直ちに捨てる MA*。SMA* と異なり親のバックアップ値を子へ伝播せず、同値の候補は生成順で処理する。

展開回数を $X$、生成辺数を $A$、上限を $M$、最大経路長を $D$ とすると、時間計算量は $O((X+A)M+AD)$、空間計算量は $O(MD+V_d)$。

## 注意点

- `max_frontier_size == 0`、負の辺、負または非有限な推定値には `std::invalid_argument` を送出する。
- OPEN 上限が探索に必要な候補数より小さい場合は、解が存在しても未発見を返したり、最適でない解を返したりし得る。十分な上限と許容的ヒューリスティックの下では A* と同じ最適解を返す。
- OPEN の各候補は復元用経路を保持する。引数の上限は OPEN の候補数に対する上限で、重複抑制表の状態数は含まない。
- `Cost{}` がゼロを表し、コスト加算と `long double` への変換が表現可能であることを前提とする。
