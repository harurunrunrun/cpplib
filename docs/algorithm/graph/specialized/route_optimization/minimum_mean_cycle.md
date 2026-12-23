---
title: Minimum Mean Cycle (最小平均重み閉路)
documentation_of: ../../../../../src/algorithm/graph/specialized/route_optimization/minimum_mean_cycle.hpp
---

重み付き有向グラフに含まれる閉路のうち、1 辺あたりの平均重みが最小のものについて、その平均重みを求める。

## API

```cpp
struct MinimumMeanCycleEdge {
    int from;
    int to;
    long long weight;
};
```

有向辺とその重みを表す。重みは負でもよい。

```cpp
optional<MinimumMeanCycleResult> minimum_mean_cycle(
    int vertex_count,
    const vector<MinimumMeanCycleEdge>& edges
)
```

```cpp
struct MinimumMeanCycleResult {
    long long numerator;
    int denominator;
    long double mean;
};
```

- `numerator / denominator`: 最小平均重みを表す既約分数（`denominator` は正）
- `mean`: 同じ値の `long double` 表現

閉路が存在しない場合（頂点数が $0$ の場合を含む）は `nullopt` を返す。

## アルゴリズム

どの閉路も 1 つの強連結成分に収まるので、成分間の辺は使わない。頂点が 1 つの成分では自己ループだけを調べる。残りの成分では頂点に局所的な番号を振り、成分内の辺で Karp 法を実行する。各成分の候補を分数のまま比較し、全体の最小値だけを約分して返す。

## 時間計算量

頂点数を $N$、辺数を $M$、強連結成分 $i$ の頂点数と内部の辺数を $N_i,M_i$ とする。強連結成分分解と辺の分類に $O(N+M)$、各成分の処理に $O(N_i M_i+N_i^2)$ かかる。頂点が複数ある成分では $M_i \ge N_i$ なので、全体で $O(N+M+\sum_i N_i M_i)$。DAG では $O(N+M)$。

## 空間計算量

DP テーブルを成分ごとに解放するため、$O(N+M+\max_i N_i^2)$。

## 注意点

- 辺の端点は $[0,N)$ でなければならない。頂点数が負の場合も含め、違反時は `runtime_error` を送出する。
- 内部計算には符号付き 128 bit 整数を使い、約分後の分子を `long long` で表せない場合は `overflow_error` を送出する。
