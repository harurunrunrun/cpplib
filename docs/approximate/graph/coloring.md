---
title: Graph Coloring Heuristics (グラフ彩色ヒューリスティック)
documentation_of: ../../../src/approximate/graph/coloring.hpp
---

`approximate::graph` 名前空間にある無向グラフの頂点彩色である。頂点番号は $[0,N)$ である。平行辺と逆向きに重複した辺は 1 本の辺として扱う。自己ループを含むグラフは拒否する（注意点を参照）。

## `ColoringResult`

`colors[v]` は頂点 $v$ の色、`color_count` は使用色数を表す。色は `0` 以上 `color_count` 未満に正規化される。

## `ColoringSearchResult`

探索法が返す結果を表す。

- `colors`: 探索中に得た最良の彩色
- `conflicts`: `tabucol` では同色辺数、`partialcol` では未彩色頂点数、`kempe_chain_interchange` では常に 0
- `iterations`: 実行した反復回数
- `converged`: 指定した色数以下の完全な適正彩色を得たか

探索法の `target_color_count` は、$N>0$ なら $[1,N]$、$N=0$ なら 0 を指定する。この範囲外では `std::invalid_argument` を送出する。同じ入力と `seed` には同じ結果を返す。

## `greedy_coloring`

```cpp
ColoringResult greedy_coloring(vertex_count, edges, order = {});
```

指定した頂点順に、利用可能な最小の色を割り当てる。空の順序は頂点番号順を表す。

- 時間計算量: $O(N+E\log N)$
- 追加空間計算量: $O(N+E)$

## `largest_first_order` / `largest_first_coloring`

次数降順、頂点番号昇順の順序を作り、その順で貪欲彩色する。

- `largest_first_order`: 時間計算量は $O(N\log N+E\log N)$、追加空間計算量は $O(N+E)$
- `largest_first_coloring`: 時間計算量は $O(N\log N+E\log N)$、追加空間計算量は $O(N+E)$

## `welsh_powell_coloring`

largest-first 順の貪欲彩色を行う。

- 時間計算量: $O(N\log N+E\log N)$
- 追加空間計算量: $O(N+E)$

## `smallest_last_order` / `smallest_last_coloring`

最小次数頂点を順に除去し、除去順を反転した smallest-last 順序を使う。

- `smallest_last_order`: 時間計算量は $O((N+E)\log N)$、追加空間計算量は $O(N+E)$
- `smallest_last_coloring`: 時間計算量は $O((N+E)\log N)$、追加空間計算量は $O(N+E)$

## `dsatur_coloring`

彩色済みの隣接頂点の色の種類数（飽和次数）が最大の頂点を選ぶ。同点なら元の次数が大きい頂点、さらに同点なら頂点番号が小さい頂点を選び、隣接頂点が使っていない最小の色を割り当てる。

未彩色の頂点をヒープで管理し、隣接頂点に新しい色が現れたときだけ飽和次数を更新する。次数 $d$ の頂点には必ず $0$ から $d$ までに空き色があるため、この範囲を含むビット列で空き色を探す。ビット列の範囲外の色も集合で管理し、飽和次数に含める。

- 時間計算量: 単純グラフでは $O((N+E)\log(N+1))$。平行辺を含む場合、隣接リストの整列に別途 $O(E\log(E+1))$ 時間を要する。
- 追加空間計算量: $O(N+E)$


## `recursive_largest_first_coloring`

Recursive Largest First（RLF）法で彩色する。未彩色部分で次数最大の頂点から色クラスを開始し、現在の色クラスに隣接する未彩色頂点を最も多く持つ頂点を追加する。同点なら候補内の次数が大きい頂点、さらに同点なら頂点番号が小さい頂点を選ぶ。

頂点を彩色するたびに未彩色の隣接頂点の次数を 1 減らす。現在の色を使えなくなった頂点は、その色で初めて候補から外れたときだけ隣接頂点の集計に加える。この集計値が等しい候補同士では、未彩色部分の次数を比較すれば候補内の次数の比較と同じ結果になる。未彩色部分で孤立した頂点には、色クラスの開始時にその色を割り当てる。

RLF の使用色数を $R$、入力辺数を $E$ とする。候補の走査は全体で $O(N^2)$、次数と集計値の更新は各色で $O(E)$ である。

- 時間計算量: 隣接リストの整列を含めて $O(E\log(E+1)+N^2+RE)$
- 追加空間計算量: $O(N+E)$

## `kempe_chain_interchange`

```cpp
ColoringSearchResult kempe_chain_interchange(
    size_t vertex_count,
    const vector<pair<size_t, size_t>>& edges,
    size_t target_color_count,
    uint64_t seed,
    size_t maximum_iterations = 100,
    vector<size_t> initial_colors = {}
);
```

最高色の頂点を低い色へ移す。直接移せない場合は 2 色で誘導される連結成分を Kempe 交換してから再彩色する。`initial_colors` を省略すると RLF 彩色を初期解に使う。指定する場合は適正彩色でなければならず、色番号は内部で正規化される。返す彩色は、目標達成の有無にかかわらず適正彩色である。

`maximum_iterations` を $I$、探索中の使用色数を $C$ とする。$R$ は初期解の生成に使った RLF の使用色数とし、初期解を指定した場合は $R=0$ とする。

- 時間計算量: $O(E\log(E+1)+N^2+RE+I N C^2(N+E))$
- 追加空間計算量: $O(N+E)$

## `tabucol`

```cpp
ColoringSearchResult tabucol(
    size_t vertex_count,
    const vector<pair<size_t, size_t>>& edges,
    size_t target_color_count,
    uint64_t seed,
    size_t maximum_iterations = 10000,
    size_t tabu_tenure = 7,
    bool aspiration = true,
    vector<size_t> initial_colors = {}
);
```

同色辺数を目的値とする TabuCol 法である。各反復で、衝突に接する頂点の色変更を差分評価する。`aspiration = true` なら、それまでの最良値を更新するタブーな手も許す。`initial_colors` の各色は $[0,K)$ であり、衝突を含んでもよい。省略時は RLF 彩色を $K$ 色へ写したものを初期解にする。最良解を返す。

`target_color_count` を $K$、`maximum_iterations` を $I$ とする。

- 時間計算量: 初期解省略時は RLF の使用色数を $R$ として $O(E\log(E+1)+N^2+RE+INK)$、指定時は $O(E\log(E+1)+NK+INK)$
- 追加空間計算量: $O(NK+N+E)$

## `partialcol`

```cpp
ColoringSearchResult partialcol(
    size_t vertex_count,
    const vector<pair<size_t, size_t>>& edges,
    size_t target_color_count,
    uint64_t seed,
    size_t maximum_iterations = 10000,
    size_t tabu_tenure = 7,
    bool aspiration = true,
    vector<size_t> initial_colors = {}
);
```

未彩色頂点数を目的値とする PartialCol 法である。未彩色頂点に色を付け、同色になる隣接頂点を未彩色へ戻す手を差分評価する。未彩色は色番号 $K$ で表す。`initial_colors` を指定する場合、各値は $[0,K]$ であり、彩色済み部分が適正彩色でなければならない。省略時はランダム順の貪欲部分彩色を使う。最良解を返す。

`target_color_count` を $K$、`maximum_iterations` を $I$ とする。

- 時間計算量: $O(E\log N+NK+I(NK+E))$
- 追加空間計算量: $O(NK+N+E)$

`initial_colors` のサイズ・色・適正性が不正なら `std::invalid_argument` を送出する。$NK$ が `size_t` で表せない場合は `std::length_error`、タブーの期限が `size_t` で表せない場合は `std::overflow_error` を送出する。

## 注意点

- 頂点番号は $[0,N)$ でなければならない。自己ループを含むグラフには `std::invalid_argument`、範囲外の端点には `std::out_of_range` を送出する。
- 不正な頂点の順列 `order` には `std::invalid_argument` を送出する。
- 明記した保証を除き、最小の色数を使う彩色を返すとは限らない。
