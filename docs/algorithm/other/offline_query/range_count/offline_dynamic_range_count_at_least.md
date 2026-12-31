---
title: Offline Dynamic Range Count At Least (オフライン動的区間下限個数) [GIVEAWAY]
documentation_of: ../../../../../src/algorithm/other/offline_query/range_count/offline_dynamic_range_count_at_least.hpp
---

一点代入と「区間内で下限以上の要素の個数」の問い合わせを、操作列が事前に分かる場合にまとめて処理する。

## OfflineDynamicRangeCountAtLeast

```cpp
class OfflineDynamicRangeCountAtLeast {
public:
    explicit OfflineDynamicRangeCountAtLeast(vector<int> initial);
    int size() const;
    void add_set(int position, int value);
    void add_count_at_least(int left, int right, int threshold);
    vector<int> solve() const;
};
```

## API

- コンストラクタ: 初期列を保持する。
- `size()`: 列長を返す。
- `add_set(position, value)`: 位置 `position` の値を `value` に変更する操作を末尾へ登録する。
- `add_count_at_least(left, right, threshold)`: 半開区間 $[\mathtt{left}, \mathtt{right})$ 内で `threshold` 以上の要素数を問い合わせる操作を末尾へ登録する。
- `solve()`: 登録順に操作を実行し、問い合わせの答えだけを順に返す。登録内容と初期列は変更しないため、再実行できる。

## 実装

長さ 256 以下の区間は、代入を順に反映した配列を直接走査する。それより長い区間は、問い合わせの下限を重複なく昇順に並べ、下限の中央の値を境に分割統治する。

- 初期値を挿入として扱い、代入は旧値の削除と新値の挿入に分ける。
- 分割の境界以上の値だけを位置に対する Fenwick 木で管理する。境界未満の下限を持つ問い合わせには、その区間の木の集計値を加算する。境界未満の値は、境界以上の下限を持つ問い合わせには寄与しない。
- 残りの寄与を求めるため、挿入・削除は値で、問い合わせは下限で左右に振り分ける。各側で操作の時系列を保つ。下限が 1 種類になったら、その下限以上の値を数える。木と振り分け用の配列は再利用する。

長い区間がすべて列全体なら、位置を区別する必要がない。代入がない場合はソートした初期列の二分探索で答える。代入がある場合は、各値以下の下限の種類数を順位とし、順位ごとの個数を Fenwick 木で管理する。下限と同じ値を含めるため、下限より順位が小さい要素の個数を列長から引く。

## 時間計算量・空間計算量

列長を $N$、操作数を $Q$ とする。

| API | 時間計算量 | 追加の空間計算量 |
| --- | --- | --- |
| コンストラクタ | $O(N)$ | $O(N)$ |
| `size()` | $O(1)$ | $O(1)$ |
| 各登録 API | 償却 $O(1)$ | 償却 $O(1)$ |
| `solve()` | $O((N+Q)\log^2(N+Q))$ | $O(N+Q)$ |

## 注意点

- 添字は 0-indexed、区間は半開区間で指定する。
- `add_set` で添字が範囲外の場合、`add_count_at_least` で $0\le \mathtt{left}\le \mathtt{right}\le N$ を満たさない場合は `runtime_error` を送出する。
- `solve()` の後にも操作を追加でき、次回の `solve()` は全操作を初めから再実行する。
