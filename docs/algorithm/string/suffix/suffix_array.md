---
title: Suffix Array (接尾辞配列) [SARRAY] [suffixarray]
documentation_of: ../../../../src/algorithm/string/suffix/suffix_array.hpp
---

接尾辞配列（Suffix Array）と LCP 配列を構築する。

## API

```cpp
std::vector<int> suffix_array(const std::string& s)
template<class T>
std::vector<int> suffix_array(const std::vector<T>& s)
template<class Sequence>
std::vector<int> lcp_array(const Sequence& s, const std::vector<int>& sa)
template<class Sequence>
std::vector<int> lcp_array(const Sequence& s)
```

- `suffix_array(s)` は、`s[sa[i]:]` が辞書順に並ぶような開始位置の置換を返す。
  `std::string` 版はバイトを符号なしとして比較し、`std::vector<T>` 版は `T` の `operator<` で比較する。
  空列では空の列を返す。
  `std::string` 版は符号なしのバイト列をそのまま SA-IS に渡す。LMS 部分文字列の名前がすべて異なる場合は、その順序を誘導整列に使う。すべて同じバイトの入力では、接尾辞の長さが短い順に添字を返す。
  整数列で最大値と最小値の差が列長未満なら、最小値からの差を SA-IS の記号として使う。一般の列では値の順序で添字を整列し、一度の走査で各値の順位を付ける。
  値域が広く長い 32 ビット以下の整数列では、サンプルに異なる値が多い場合に値と元の添字を一つの整数にまとめて整列する。
  座標圧縮を行った場合は、値の種類数 $\sigma$ と $N$ から、同じ種類数のランダムな列なら数回のダブリング（接頭辞長を倍々にした基数ソート）で同順位の接尾辞が $N/64$ 個以下に減ると見込めるときに、ダブリングを使う。残った同順位の組だけをその中で整列して仕上げる。
  見込めない場合、または列が周期的で隣接する値の組や短い部分列の種類が見込みより明らかに少ない場合や、ダブリングの途中で同順位の接尾辞が見込みより明らかに多い場合は、同じ SA-IS を使う。
  接尾辞配列は一意なので、どちらを使っても結果は同じである。
- `lcp_array(s, sa)` は長さ `max(0, N - 1)` の列を返し、`lcp[i]` は接尾辞 `sa[i]` と `sa[i+1]` の LCP 長である。
  `sa` が長さ $N$ の置換でなければ `std::runtime_error` を送出する。
- `lcp_array(s)` は接尾辞配列を内部で構築し、同じ LCP 列を返す。

## API 別の時間計算量・空間計算量

$N = \lvert s\rvert$ とする。

| API | 時間計算量 | 空間計算量（出力・追加領域） |
| --- | --- | --- |
| `suffix_array(const std::string& s)` | $O(N)$ | $O(N)$ |
| `suffix_array(const std::vector<T>& s)` | 値の幅が列長未満の整数列では $O(N)$。一般には $O(N\log N)$ | $O(N)$ |
| `lcp_array(s, sa)` | $O(N)$ | $O(N)$ |
| `lcp_array(const std::string& s)` | $O(N)$ | $O(N)$ |
| `lcp_array(const std::vector<T>& s)` | 値の幅が列長未満の整数列では $O(N)$。一般には $O(N\log N)$ | $O(N)$ |

## 注意点

- 返す位置はすべて 0-indexed である。
- 対応する入力型は `std::string` と `std::vector<T>` のみである。
