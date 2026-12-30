---
title: Binary Tree Traversal Compatibility (二分木巡回順整合判定) [TREEORD]
documentation_of: ../../../../src/algorithm/tree/construction/binary_tree_traversal_compatibility.hpp
---

preorder・postorder・inorder の 3 つの列が、同じ二分木の巡回順を表せるかを判定する。

## API

```cpp
template<int MAX_SIZE = -1>
bool binary_tree_traversal_compatibility(
    const std::vector<int>& preorder,
    const std::vector<int>& postorder,
    const std::vector<int>& inorder
)
```

3 つの列が整合するなら `true` を返す。引数の順序は preorder, postorder, inorder である。
内部では `binary_tree_traversals_compatible<MAX_SIZE>(preorder, inorder, postorder)` を呼ぶ。

各部分木で preorder の先頭と postorder の末尾を照合し、inorder 内の位置から左右に分割する。子配列は構築しない。`MAX_SIZE` を指定すると、区間分割を始める前に 3 列それぞれの長さが容量以内か検査する。

```cpp
bool result = binary_tree_traversal_compatibility(preorder, postorder, inorder);
bool fixed = binary_tree_traversal_compatibility<100000>(preorder, postorder, inorder);
```

## 時間計算量

$N$ を列の長さとする。期待 $O(N)$ 時間（ハッシュ衝突時は最悪 $O(N^2)$ 時間）、追加空間は容量指定の有無によらず $O(N)$ である。inorder のキーを位置配列で管理できる場合の時間計算量は最悪 $O(N)$ である。

## 注意点

- キーは各列の中で相異なる必要がある。
- 長さの不一致・重複・要素集合の不一致・巡回順の不整合では `false` を返す。
- いずれかの列の長さが `MAX_SIZE` を超える場合は `std::runtime_error` を送出する。
