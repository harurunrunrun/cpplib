---
title: Sparse Undirected Component Count (疎頂点無向グラフの連結成分数) [FOXLINGS]
documentation_of: ../../../../../src/algorithm/graph/connectivity/components/sparse_undirected_component_count.hpp
---

頂点数に比べて辺に現れる頂点が少ない無向グラフの連結成分数を、端点を共有する辺をまとめて求める。

## sparse_undirected_component_count

```cpp
long long sparse_undirected_component_count(
    long long vertex_count,
    const vector<pair<long long, long long>>& edges
);
```

## 引数

- `vertex_count`: 頂点数 $N$。頂点番号は `long long` で扱う。
- `edges`: 無向辺の列。

## 戻り値

孤立頂点を含むグラフ全体の連結成分数。

## 計算方法

端点を検査し、自己ループと連続する同じ無向辺の重複を省く。残った辺の両端を辺番号とともに頂点番号順にソートする。同じ頂点に接する辺を Union-Find で併合すれば、辺を含む各連結成分がちょうど 1 集合になる。これに、頂点数からソート中に現れた異なる頂点数を引いた孤立頂点数を加える。自己ループだけを持つ頂点も後者に含める。

## API別の時間計算量・空間計算量

辺数を $M$ とする。

| API | 時間計算量 | 空間計算量 |
| --- | --- | --- |
| `sparse_undirected_component_count` | $O(M \log (M + 1))$ | $O(M)$ |

## 注意点

- `vertex_count` は非負、各端点は $[0, N)$ でなければならない。違反時は `std::runtime_error` を送出する。
- 自己ループと多重辺は連結成分数を変えない。
- 長さ $N$ の配列を確保しないため、`vertex_count` が大きくても辺数に比例するメモリしか使わない。
