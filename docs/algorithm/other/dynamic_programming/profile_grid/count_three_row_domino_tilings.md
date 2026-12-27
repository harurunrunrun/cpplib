---
title: Three-Row Domino Tilings (3行ドミノ敷き詰め数) [M3TILE]
documentation_of: ../../../../../src/algorithm/other/dynamic_programming/profile_grid/count_three_row_domino_tilings.hpp
---

高さ $3$ の長方形を $1\times2$ のドミノで敷き詰める方法の数を、列ごとのビット DP でコンパイル時に求め、問い合わせ時に表を参照する。

## count_three_row_domino_tilings

```cpp
std::uint64_t count_three_row_domino_tilings(int width);
```

幅 `width` の盤面を隙間なく覆う方法の数を返す。`width == 0` では $1$ を返す。

## API別の時間計算量・空間計算量

| API | 時間計算量 | 空間計算量 |
| --- | --- | --- |
| `count_three_row_domino_tilings` | $O(1)$ | $O(1)$ |

隣り合う 2 列には少なくとも 2 通りの敷き詰め方があり、各組で独立に選べる。幅 128 では少なくとも $2^{64}$ 通りになるため、それより小さい幅だけを表に格納すればよい。途中の状態で初めてオーバーフローする幅は 68 であり、この幅以上では例外を送出する。

## 注意点

- 負の幅では `std::runtime_error` を送出する。
- 途中の値が `std::uint64_t` に収まらない場合は `std::overflow_error` を送出する。
