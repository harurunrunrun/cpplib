---
title: Maximum Histogram Perimeter Permutations (ヒストグラム最大周長と順列数) [HIST2]
documentation_of: ../../../../../src/algorithm/other/dynamic_programming/assignment_subset/maximum_histogram_perimeter_permutations.hpp
---

高さが相異なる幅 $1$ の棒を並べたヒストグラムについて、周長の最大値と、それを達成する並べ方（順列）の個数を返す。

並び順を $h_{p_0}, \ldots, h_{p_{N-1}}$ とすると、周長は $h_{p_0} + h_{p_{N-1}} + \sum_{i} \lvert h_{p_{i+1}} - h_{p_i} \rvert + 2N$ である。

## HistogramPerimeterPermutations

```cpp
struct HistogramPerimeterPermutations {
    long long maximum_perimeter;
    unsigned long long permutation_count;
};
```

## maximum_histogram_perimeter_permutations

```cpp
HistogramPerimeterPermutations maximum_histogram_perimeter_permutations(
    const std::vector<int>& heights
);
```

`heights` が空なら `{0, 1}` を返す。

## 計算方法

$N > 0$ とし、$K = \lceil N/2 \rceil$ とする。高さの上位 $K$ 本を山、下位 $K-1$ 本を谷として、山から始めて交互に並べる。
$N$ が偶数なら、残る下から $K$ 番目の棒を両端を含む $N$ 通りの位置のいずれかに挿入する。

この構成が最適であることは、ヒストグラムを水平に切ると分かる。
上位 $j$ 本だけを横切る高さでの連続区間数は、棒の本数とそれらを隔てる残りの棒の本数から、最大でも $\min(j,N-j+1)$ である。
各区間は左右に縦辺を持つ。上の構成では、$j \le K$ なら上位の棒が互いに離れ、$j > K$ なら残る棒が両端になく互いに離れるため、すべての高さでこの上限を達成する。

高さが相異なるので、最大周長を達成するにはどの層でも上限を達成する必要がある。
奇数の場合、$j=K$ で山と谷の交互配置が決まる。
偶数の場合、$j=K$ で山同士が隣り合わず、$j=K+1$ で谷が両端になく互いに隣り合わない。
したがって上位 $K+1$ 本のうち隣り合うのはちょうど一組で、そこには下から $K$ 番目の棒が含まれる。これを取り除くと交互配置に戻る。

最大周長は $2(N+\text{山の高さの総和}-\text{谷の高さの総和})$ である。
山と谷はそれぞれ自由に並べ替えられるので、順列数は奇数の場合 $K!(K-1)!$、偶数の場合 $N K!(K-1)!$ となる。

## API別の時間計算量・空間計算量

| API | 時間計算量 | 空間計算量 |
| --- | --- | --- |
| `maximum_histogram_perimeter_permutations` | $O(N\log N)$ | $O(N)$ |

## 注意点

- 高さは正かつ相異なる必要がある。違反時は `std::runtime_error` を送出する。
- $N \le 30$ でなければならず、$N \ge 31$ では `std::runtime_error` を送出する。
- 順列の個数は `unsigned long long` で数え、オーバーフローは検査しない。
