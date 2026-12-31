---
title: Bottom-Left Rectangle Packing (左下詰め長方形パッキング)
documentation_of: ../../../src/approximate/packing/bottom_left_packing.hpp
---

入力順に、各長方形を既存のビンの中で最も下、同じ高さなら最も左の候補位置へ配置するヒューリスティックである。

## API

### `bottom_left_rectangle_packing(rectangles, bin_width, bin_height, allow_rotation = false, fill_holes = false)`

`fill_holes = false` では配置済み長方形の辺から作る候補点を調べ、`true` ではすべての $x$ 端点と $y$ 端点の直積を候補点として調べる（穴埋め版）。

ビンは作成順に調べ、最初に配置できるビンを使う。同じビンでは $y$、$x$ の順に小さい位置を優先し、同じ位置なら回転しない向きを優先する。通常版では候補点をこの順序で調べ、最初に配置できた位置で探索を終える。

穴埋め版では直積を保存せず、候補の高さを昇順に調べる。各高さ・向きについて $x=0$ から始め、配置済みの長方形を左端の昇順に走査する。重なる長方形があれば、その右端より手前まで重なりが続くため、右端へ直接進む。右端自体は候補座標である。左端が配置しようとする長方形の右端以上になれば、それ以降の長方形とは重ならない。

長方形数を $N$ とすると、両版とも最悪時間計算量は $O(N^3)$、返値を含む空間計算量は $O(N)$ である。穴埋め版では配置済みの長方形が $k$ 個あるビンについて、候補の高さは最大 $k+1$ 通りで、各高さの処理は $O(k+1)$ 時間である。

### `bottom_left_fill_rectangle_packing(rectangles, bin_width, bin_height, allow_rotation = false)`

`fill_holes = true` を指定した `bottom_left_rectangle_packing` の短縮形。計算量は穴埋め版と同じ。

## 注意点

- `Size` は比較、四則演算、`long double` への変換ができなければならない。
- ビンと長方形の寸法は正の有限値で、各長方形は（回転を許す場合はいずれかの向きで）空のビンに収まらなければならない。不正な入力では `std::invalid_argument` を送出する。
- 使用ビン数の最適性は保証しない。
