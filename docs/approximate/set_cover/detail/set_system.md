---
title: Set System Helpers (集合系補助)
documentation_of: ../../../../src/approximate/set_cover/detail/set_system.hpp
---

集合被覆のヒューリスティックが共有する、集合系の正規化と増分（gain）更新のための内部 API である。宇宙の大きさを $U$、集合数を $M$、入力の総要素数を $R$、各集合内の重複を除いた後の総要素数を $L$ とする。

## API

### `SetSystem`

正規化済み集合列 `sets` と、各要素を含む集合添字列 `incidence` を保持する。空間計算量は $O(U+M+L)$。

### `normalize_set_system(universe_size, input)`

集合を添字順に走査し、各要素の所属先の末尾と現在の集合が異なる場合だけ添字を追加する。続いて要素を昇順に走査し、各所属先へ書き戻して重複のない昇順の集合列を得る。時間計算量は $O(U+M+R)$、追加空間計算量は $O(U+M+L)$。

### `GainEntry`, `GainEntryLess`

`GainEntry` は増分（未被覆要素数）`gain` と集合添字 `index` を保持する。`GainEntryLess` は `std::priority_queue` で gain の大きい順、同値なら添字の小さい順に取り出されるような比較である。比較の時間・追加空間計算量は $O(1)$。

### `cover_set(selected, system, covered, gains, on_gain_changed)`

集合 `selected` で新たに覆われる要素に印を付け、その要素を含む全集合の `gains` を 1 減らして `on_gain_changed(set_index, new_gain)` を呼ぶ。時間計算量は走査した `incidence` の要素数と、コールバックの実行時間の総和に比例する。追加空間計算量は $O(1)$。

### `select_sets(system, covered, maximum_sets, less)`

全要素が未被覆の状態から、指定された優先順に集合を高々 `maximum_sets` 個選び、選択順の添字列を返す。未被覆要素数が減ると優先度は上がらないので、ヒープ内の古い値は先頭に来たときだけ更新する。ヒープには各集合の候補が高々 1 件ずつ入る。時間計算量は $O(M+L\log(1+M))$、追加空間計算量は $O(M)$。

### `collect_elements(covered, desired_state)`

指定状態の要素添字を昇順で返す。時間・追加空間計算量は $O(U)$。

## 注意点

- 名前空間 `approximate::set_cover::detail` の内部 API である。
- `normalize_set_system` は範囲外の要素に対して `std::out_of_range` を投げる。
- `cover_set` は配列の大きさと `selected` の妥当性を検査しない。
