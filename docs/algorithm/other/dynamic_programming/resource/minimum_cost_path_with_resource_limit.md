---
title: Minimum-Cost Path with Resource Limit (資源上限制約付き最小費用経路) [FISHER]
documentation_of: ../../../../../src/algorithm/other/dynamic_programming/resource/minimum_cost_path_with_resource_limit.hpp
---

各辺が資源の使用量と費用をもつ有向グラフで、始点から終点への歩道（同じ頂点や辺を何度通ってもよい経路）のうち、資源の使用量の合計が上限以下で費用が最小のものを求める。使用した資源量の小さい順に頂点への最小費用を更新する。

## ResourceConstrainedEdge

```cpp
struct ResourceConstrainedEdge {
    int to;
    int resource_usage;
    long long cost;
};
```

有向辺の終点、資源の使用量（正）、費用（非負）を表す。

## ResourceConstrainedPathResult

```cpp
struct ResourceConstrainedPathResult {
    long long cost;
    int resource_used;
};
```

最小の費用と、その経路が使用した資源量を表す。最小費用を達成する経路が複数ある場合は、資源の使用量が最小のものを返す。

## minimum_cost_path_with_resource_limit

```cpp
std::optional<ResourceConstrainedPathResult>
minimum_cost_path_with_resource_limit(
    const std::vector<std::vector<ResourceConstrainedEdge>>& graph,
    int source,
    int target,
    int resource_limit
);
```

到達可能なら結果を返し、資源の上限内で到達できなければ `std::nullopt` を返す。`source == target` なら費用・資源使用量ともに $0$ である。

## アルゴリズム

資源上限以下の辺の使用量の最大値を $U$ とする。使用量 $r$ の状態からの遷移先は $r+1$ から $r+U$ までに限られる。そのため、費用表を $U+1$ 行の循環バッファにし、処理済みの行を再利用できる。

同じ頂点により少ない資源で同額以下の費用で到達済みなら、そこから先の経路を同じようにたどれるので、現在の状態は展開しない。また、費用は非負なので、すでに得た終点の費用以上の状態から答えは改善しない。終点の費用は厳密に小さくなったときだけ更新し、同額なら最初に見つかった最小の資源使用量を保つ。

## API別の時間計算量・空間計算量

$V$ を頂点数、$E$ を辺数、$R$ を `resource_limit` とする。使用量が $R$ 以下の辺がなければ $U=0$ とする。

| API | 時間計算量 | 空間計算量 |
| --- | --- | --- |
| `minimum_cost_path_with_resource_limit` | $O((R+1)(V+E))$ | $O((U+1)V)$ |

## 注意点

- `graph` は空であってはならず、`source`、`target`、各辺の `to` は頂点範囲内でなければならない。
- `resource_limit` は非負、各辺の `resource_usage` は正、`cost` は非負でなければならない。資源の使用量が正なので、使用した資源量の小さい順に状態を処理できる。
- 前提に違反した場合は `std::runtime_error`、最小費用が `long long` に収まらない場合は `std::overflow_error` を送出する。
