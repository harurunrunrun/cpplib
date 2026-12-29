---
title: Radix Heap (基数ヒープ)
documentation_of: ../../../../src/structure/heap/priority_queue/radix_heap.hpp
---

取り出すキーが単調非減少であるような、符号なし整数キー用の優先度付きキュー（最小値を取り出す）。

## API

```cpp
template<class Key, class Value>
class RadixHeap;  // Key は符号なし整数型

RadixHeap()
bool empty() const
size_t size() const
Key last_popped_key() const
bool has_current_key() const
void push(Key key, const Value& value)
void push(Key key, Value&& value)
const pair<Key, Value>& top()
pair<Key, Value> pop()
```

`top` はキーが最小の要素を返し、`pop` はそれを削除して返す。`last_popped_key` は基準となるキー（直近の `top` または `pop` で選んだ最小キー、初期値 $0$）を返す。`has_current_key` は、基準キーと等しい要素が残っているかを返す。
同じ最小キーを持つ値どうしの順序は規定しない。
次のバケットが 1 要素のみで、小さなバッファを再利用でき、要素のムーブが例外を投げない場合、`pop` はその場で要素を取り出す。
それ以外でバケット内の全要素のキーが等しいときは、バケットごと最小キーの位置へ移す。最下位ビットだけが基準キーと異なるバケットでは、全キーが等しいため一致判定の走査を省く。
再配置先のバケット番号は必ず元より小さくなるため、元のバケットを直接走査できる。空になったバケットの小さなバッファを次の挿入に再利用する。

## 時間計算量

$W$ を `numeric_limits<Key>::digits` とする。

- `empty`、`size`、`last_popped_key`、`has_current_key`、`push`: $O(1)$（`push` は償却）
- `top`、`pop`: 償却 $O(W)$
- $M$ 回の `push`/`pop` 全体: $O(MW)$

## 空間計算量

$O(N+W)$（$N$ は要素数）。

## 注意点

- `last_popped_key()` 未満のキーを `push` すると `std::invalid_argument` を送出する。
- 空のヒープへの `top`、`pop` は `std::out_of_range` を送出する。
