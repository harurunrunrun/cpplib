---
title: Negative-Weight Single-Source Shortest Paths (負辺あり単一始点最短経路)
documentation_of: ../../../../../src/algorithm/graph/shortest_path/source/negative_sssp.hpp
---

負辺を含む重み付き有向グラフの単一始点最短経路を求める。`NegativeSSSP` に隣接リストと始点を渡すと、各頂点への最短距離と経路を取得できる。始点から到達可能な負閉路も検出する。

## 使用例

`src/algorithm/graph/shortest_path/source/negative_sssp.hpp` をインクルードする。
`graph[u]` の各要素は `(行き先, 重み)` の順に並べる。頂点番号は 0 始まり。

```cpp
std::vector<std::vector<std::pair<int, long long>>> graph(4);
graph[0].emplace_back(1, 4);
graph[0].emplace_back(2, 1);
graph[1].emplace_back(2, -7);
graph[3].emplace_back(3, -1);

const NegativeSSSP sssp(graph, 0);
if(!sssp.has_negative_cycle){
    auto path = sssp.path_to(2);                    // {0, 1, 2}
    auto text = NegativeSSSP::decimal(sssp.dist[2]); // "-3"
    bool unreachable = sssp.dist[3] == NegativeSSSP::INF; // true
}
```

頂点 3 の負の自己ループは始点 0 から到達できないため、上の例では距離を取得できる。辺 $2 \to 3$ を追加して再計算すると `has_negative_cycle` が真になり、`dist` と `parent` はともに空になる。

## インターフェース

```cpp
template<class Edge>
NegativeSSSP(const std::vector<std::vector<Edge>>& graph, int source)
```

辺には `std::pair<int, int>`、`std::pair<int, long long>`、または `to` と `cost` をこの順に持つ 2 要素の構造体を使える。重みは符号付き 64 ビット以内の整数で、多重辺と自己ループを許す。入力グラフは変更しない。

| メンバ | 意味 |
| --- | --- |
| `has_negative_cycle` | 始点から到達できる負閉路があるときに限り真。 |
| `dist[v]` | 頂点 $v$ への最短距離。型は `NegativeSSSP::I`（`long long`）。到達不能なら `NegativeSSSP::INF`（`LLONG_MAX`）。 |
| `parent[v]` | 復元する経路で $v$ の直前にある頂点。始点では始点自身、到達不能なら $-1$。 |
| `path_to(t)` | 始点と終点を含む最短経路を `std::vector<int>` で返す。到達不能または負閉路検出時は空。 |
| `NegativeSSSP::decimal(x)` | 符号付き 64 ビットの距離を十進文字列に変換する。`INF` の場合は文字列 `"INF"` を返す。 |

負閉路を検出した場合は、`dist` と `parent` を添字で参照できない。負閉路の影響を頂点ごとに判定したい場合は `bellman_ford` を使う。

### 辺を 1 本ずつ追加する場合

```cpp
NegativeSSSP::Solver solver(3);
solver.reserve_edges(2);
solver.add(0, 1, 4);
solver.add(1, 2, -7);
auto dist = solver.run(0);
auto path = solver.path_to(2);
```

`Solver(n, seed)` の乱数シードは省略できる。`reserve_edges(m)` は辺の格納領域を事前に確保する。`run(s)` と `run_integer(s)` は `std::vector<long long>` を返し、負閉路検出時は空になる。`run_integer(s)` は整数の被約費用を使う処理を優先する。いずれかを 1 インスタンスにつき 1 回だけ呼ぶ。

## アルゴリズム

DAG ではトポロジカル順に辺を緩和する。一般のグラフでは、始点から到達可能な部分に限定し、同じ向きの平行辺を最小重みの 1 本にまとめる。強連結成分内で分岐の少ない経路を縮約し、必要に応じて重みのスケーリングとランダムな分割を行う。

ポテンシャル $p$ に対し、辺 $(u,v)$ の重みを $w(u,v)+p(u)-p(v)$ に変えると、始点 $s$ から終点 $t$ までの経路の重みはどの経路でも $p(s)-p(t)$ だけ変化する。被約費用がすべて非負になれば、Dijkstra 法の結果からこの差を引いて元の最短距離を求められる。

## 時間計算量

頂点数を $N$、辺数を $M$、復元する経路の頂点数を $L$ とする。

- 隣接リストの取り込みと DAG の処理は $O(N+M)$。辺の追加は償却 $O(1)$。
- スケーリングを使う部分問題で、頂点数を $n$、正規化後の最小辺重みを $-W < 0$ とすると、処理する桁数は $O(\log(2+nW))$。各桁の処理時間は分割と緩和の回数に依存する。最後の Dijkstra 法は全体で $O((N+M)\log(N+1))$。
- `path_to(t)` は $O(1+L)$、`decimal(x)` は出力桁数に比例する。構築後に保持する距離列と親配列は合わせて $O(N)$ 領域を使う。

## 注意点

- 辺の重みの絶対値の最大値を $C$（辺がなければ $0$）とし、$\max(N,M)C \le 2^{63}-1$ を仮定する。有限な最短距離の絶対値は $(N-1)C$ 以下なので、`LLONG_MAX` を到達不能の印に使える。
- スケーリングでは重みを部分問題の頂点数に応じて拡大するため、内部計算には `__int128_t` も使う。
- $1 \le N \le \lfloor \mathrm{INT\_MAX}/4 \rfloor$、$0 \le M \le \mathrm{INT\_MAX}-N$ とする。始点や辺の端点が範囲外の場合、または頂点数や辺数が上限を超える場合は `std::out_of_range` を送出する。

## 参考文献

- [Li and Mowry, A Bottom-Up Algorithm for Negative-Weight SSSP with Integrated Negative Cycle Finding](https://arxiv.org/abs/2411.19449)
- [Li, Mowry and Rao, Faster Negative-Weight Shortest Paths and Directed Low-Diameter Decompositions](https://arxiv.org/abs/2510.22721)
