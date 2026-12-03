---
title: Static Range Distinct Count Query (静的区間内の異なる値の個数クエリ) [DQUERY] [static_range_count_distinct]
documentation_of: ../../../../src/algorithm/range/static_query/static_range_count_distinct.hpp
---

静的配列の半開区間に含まれる相異なる値の個数を返す。
各位置について直前の同じ値の出現位置を求め、それを Wavelet Matrix に載せて数える。

## API

### テンプレート引数・コンストラクタ

```cpp
template<
    class T,
    int MAX_SIZE = -1,
    class Hash = std::hash<T>,
    class KeyEqual = std::equal_to<T>
>
class StaticRangeCountDistinct {
public:
    explicit StaticRangeCountDistinct(const vector<T>& values);
    int count(int left, int right) const;
    int count_distinct(int left, int right) const;
    int size() const noexcept;
};
```

```cpp
StaticRangeCountDistinct<int> dynamic(values);          // 実行時サイズに合わせた std::vector を使う
StaticRangeCountDistinct<int, 100000> fixed(values);    // 容量 100000 の固定長版
```

## テンプレート引数・引数・戻り値

- `T`: 配列の要素型。
- `MAX_SIZE`: 配列長の上限。省略時の `-1` は可変長版（実行時サイズに合わせて確保する）を表す。`0` 以上を指定すると、その容量の固定長版になる。
- `Hash`, `KeyEqual`: `T` に対するハッシュ関数と等値比較。
- `values`: 問い合わせ対象の静的な列。
- `left`, `right`: 0-indexed の半開区間 `[left, right)`。
- `count`, `count_distinct`: 区間に現れる相異なる値の個数を返す。
  `count_distinct` は `count` の別名である。空区間では `0` を返す。
- `size()`: 構築時の `values.size()` を返す。

## 時間計算量・空間計算量

$N$ を列長、$R$ を直前の出現位置を持つ要素の数、$B$ をそれらの位置のビット幅とする。出現位置がある要素だけを Wavelet Matrix に格納し、ビット辞書で元の区間を繰り返し出現だけの区間に写す。全要素が同じ場合とすべて異なる場合は問い合わせに必要な行列の構築を省く。標準のハッシュと等値比較を使う整数列では、最大値と最小値の差が $N$ 未満なら前回の出現位置を配列で管理する。

| API | 時間計算量 | 追加空間計算量 |
| --- | --- | --- |
| コンストラクタ | 期待 $O(N+R(B+1))$、ハッシュの最悪ケースで $O(N^2+R(B+1))$ | $O(N+R(B+1))$ |
| `count(left, right)`, `count_distinct(left, right)` | $O(B+1)$、全要素が同じ場合とすべて異なる場合は $O(1)$ | $O(1)$ |
| `size()` | $O(1)$ | $O(1)$ |

固定長版では各ビット辞書が `MAX_SIZE` 分の容量を持つ。行列の構築時の初期化を含む上限は $O((1+B)(\texttt{MAX_SIZE}+1) + N)$。

## 注意点

- `MAX_SIZE` を指定した場合、`values.size() > MAX_SIZE` なら `std::runtime_error` を送出する。
- `left < 0`、`right < left`、`right > size()` のいずれかなら `std::runtime_error` を送出する。
- `Hash` と `KeyEqual` は互いに整合し、同値な要素に同じハッシュ値を返す必要がある。
- `Hash` と `KeyEqual` はデフォルト構築可能でなければならない。
- 構築後の列は変更できない。
