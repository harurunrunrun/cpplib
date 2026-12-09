---
title: Gabow Maximum Cardinality Matching (Gabow 法による一般グラフの最大マッチング) [general_matching]
documentation_of: ../../../../src/algorithm/matching/general/gabow_matching.hpp
---

無向一般グラフで、端点を共有しない辺を最大本数選ぶ。頂点数を $N$、自己ループを除く入力辺数を $M$ とすると、時間計算量は $O(N+M\sqrt{N})$、作業領域は $O(N+M)$。

## 使い方

```cpp
GabowMatching graph(4);
graph.add_edge(0, 1);
graph.add_edge(1, 2);
graph.add_edge(2, 0);
graph.add_edge(0, 3);

const auto [cardinality, mate] = graph.solve();
// cardinality == 2, mate == {3, 2, 1, 0}
```

| API | 動作 | 時間計算量 |
| --- | --- | --- |
| `GabowMatching(n)` | 頂点番号が $0$ 以上 $n$ 未満の空グラフを作る | $O(1)$ |
| `vertex_count() const` | 頂点数を返す | $O(1)$ |
| `edge_count() const` | 追加した辺の本数を返す。多重辺はそれぞれ数える | $O(1)$ |
| `add_edge(u, v)` | 無向辺を追加する。自己ループは無視する | 償却 $O(1)$ |
| `solve() const` | 最大マッチングの辺数と頂点ごとの相手を返す | $O(N+M\sqrt{N})$ |

戻り値は `GabowMatchingResult` 型で、`int cardinality` と長さ $N$ の `std::vector<int> mate` を持つ。未マッチの頂点には `-1` が入る。選ばれた辺は `v < mate[v]` を満たす組を列挙すると一度ずつ得られる。`solve()` はグラフを変更せず、辺の追加後にも呼び直せる。

## アルゴリズム

入力順の貪欲法で、非孤立頂点数から決まる上限に達すれば、その場で答えを返す。密なグラフで上限までの不足が小さい場合は、マッチ辺の両端と異なる二つの未マッチ頂点を結ぶ長さ $3$ の増加路も、入力を一度走査して探す。上限に達しなければ、孤立頂点を除いて隣接リストを連続配列に詰める。残っている隣接辺が少ない頂点を優先して極大マッチングを作り、以下の探索を繰り返す。

1. マッチ済みの辺に重み $2$、残りに重み $0$ を与える。Edmonds の重み付き探索で、双対変数が最初に増加路を許す時刻を求める。辺のスラックが $0$ になる時刻を整数のバケットで管理し、双対変数は頂点のラベルと現在時刻から求める。
2. その時刻より前に作られた blossom を縮約する。双対制約が等号になる辺を元の隣接リスト上でたどり、頂点を共有しない最短増加路の極大集合を深さ優先で探す。探索時に記録した辺を使って各経路を元の頂点に展開し、一括でマッチングを更新する。

探索木の辺の縮約には `IncrementalTreeSetUnion` を使う。各フェーズの辺走査・縮約・経路復元は合計 $O(M)$ 時間で、最短増加路をまとめて処理するためフェーズ数は $O(\sqrt{N})$。最後に全頂点の対応を復元する。深さ優先探索と blossom の展開は明示的なスタックで行う。

## 注意点

- 最大解が複数あるときは、そのうちの一つを返す。辺を追加する順序によって対応が変わることがある。
- 負の頂点数、および範囲外の端点は `std::runtime_error` になる。端点の検査は自己ループの除去より先に行う。
- 探索木の人工的な根にも番号を割り当てるため、頂点数が `std::numeric_limits<int>::max()` の場合は `std::length_error` になる。

## 参考文献

Harold N. Gabow, “The Weighted Matching Approach to Maximum Cardinality Matching,” 2017. [arXiv:1703.03998](https://arxiv.org/abs/1703.03998)
