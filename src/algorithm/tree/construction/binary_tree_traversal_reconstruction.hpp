#ifndef CPPLIB_SRC_ALGORITHM_TREE_CONSTRUCTION_BINARY_TREE_TRAVERSAL_RECONSTRUCTION_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_TREE_CONSTRUCTION_BINARY_TREE_TRAVERSAL_RECONSTRUCTION_HPP_INCLUDED

#include "../../../structure/array/static_or_vector.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <functional>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>

template<int MAX_SIZE = -1>
struct BinaryTreeTraversalResult{
    static_assert(MAX_SIZE >= -1);

    bool valid = false;
    int node_count = 0;
    int root = -1;
    cpplib_detail::StaticOrVector<int, (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(static_cast<std::size_t>(MAX_SIZE)))> left_child;
    cpplib_detail::StaticOrVector<int, (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(static_cast<std::size_t>(MAX_SIZE)))> right_child;

    BinaryTreeTraversalResult() noexcept(MAX_SIZE >= 0){}

    BinaryTreeTraversalResult(const BinaryTreeTraversalResult& other) noexcept(MAX_SIZE >= 0):
        valid(other.valid),
        node_count(other.node_count),
        root(other.root){
        left_child.resize(static_cast<std::size_t>(node_count));
        right_child.resize(static_cast<std::size_t>(node_count));
        std::copy_n(other.left_child.begin(), node_count, left_child.begin());
        std::copy_n(other.right_child.begin(), node_count, right_child.begin());
    }

    BinaryTreeTraversalResult(BinaryTreeTraversalResult&& other) noexcept(MAX_SIZE >= 0):
        BinaryTreeTraversalResult(
            static_cast<const BinaryTreeTraversalResult&>(other)
        ){}

    BinaryTreeTraversalResult& operator=(const BinaryTreeTraversalResult& other) noexcept(MAX_SIZE >= 0){
        if(this == &other) return *this;
        valid = other.valid;
        node_count = other.node_count;
        root = other.root;
        left_child.resize(static_cast<std::size_t>(node_count));
        right_child.resize(static_cast<std::size_t>(node_count));
        std::copy_n(other.left_child.begin(), node_count, left_child.begin());
        std::copy_n(other.right_child.begin(), node_count, right_child.begin());
        return *this;
    }

    BinaryTreeTraversalResult& operator=(BinaryTreeTraversalResult&& other) noexcept(MAX_SIZE >= 0){
        return *this = static_cast<const BinaryTreeTraversalResult&>(other);
    }

    int size() const noexcept{
        return node_count;
    }

    bool empty() const noexcept{
        return node_count == 0;
    }

    explicit operator bool() const noexcept{
        return valid;
    }
};

namespace binary_tree_traversal_reconstruction_detail{

struct Segment{
    int preorder_begin;
    int inorder_begin;
    int postorder_begin;
    int length;
    int* root;
};

template<int MAX_SIZE, class Key, class Hash, class KeyEqual>
bool check(
    const std::vector<Key>& preorder,
    const std::vector<Key>& inorder,
    const std::vector<Key>& postorder,
    Hash& hash,
    KeyEqual& equal,
    BinaryTreeTraversalResult<MAX_SIZE>* result
){
    if(
        preorder.size() > static_cast<std::size_t>(MAX_SIZE)
        || inorder.size() > static_cast<std::size_t>(MAX_SIZE)
        || postorder.size() > static_cast<std::size_t>(MAX_SIZE)
    )[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: capacity exceeded "
            "(reconstruct_binary_tree_traversals)."
        );
    }

    if(preorder.size() != inorder.size() || preorder.size() != postorder.size()){
        return false;
    }
    const int n = cpplib_detail::checked_int_size(preorder.size());
    if(result){
        result->node_count = n;
        result->left_child.resize(preorder.size());
        result->right_child.resize(preorder.size());
        std::fill_n(result->left_child.begin(), n, -1);
        std::fill_n(result->right_child.begin(), n, -1);
    }
    if(n == 0) return true;
    if(!equal(preorder.front(), postorder.back())) return false;

    const auto visit = [&](auto position){
        // Defer the larger child. Each extra pending segment at least
        // halves the current length, even for a highly skewed tree.
        std::array<Segment, std::numeric_limits<int>::digits> pending;
        int count = 0;
        Segment current{0, 0, 0, n, result ? &result->root : nullptr};
        for(;;){
            const auto [pre, in, post, length, root] = current;
            const int vertex = position(preorder[pre]);
            // Each inorder position can be used only once: the child
            // intervals are disjoint and exclude their parent's position.
            if(vertex < in || vertex >= in + length ||
               !equal(inorder[vertex], postorder[post + length - 1])) return false;
            if(root) *root = vertex;
            const int left_size = vertex - in;
            const int right_size = length - left_size - 1;
            if(left_size == 0 && right_size == 0){
                if(count == 0) return true;
                current = pending[--count];
                continue;
            }
            const Segment left{
                pre + 1, in, post, left_size,
                result ? &result->left_child[vertex] : nullptr
            };
            const Segment right{
                pre + 1 + left_size, vertex + 1, post + left_size, right_size,
                result ? &result->right_child[vertex] : nullptr
            };
            if(left_size == 0) current = right;
            else if(right_size == 0) current = left;
            else if(left_size <= right_size){
                pending[count++] = right;
                current = left;
            }else{
                pending[count++] = left;
                current = right;
            }
        }
    };

    if constexpr((std::is_same_v<Key, int> || std::is_same_v<Key, long long>) &&
                 std::is_same_v<Hash, std::hash<Key>> &&
                 std::is_same_v<KeyEqual, std::equal_to<Key>>){
        // Try the interval of radius n-1 around the first key. Unsigned
        // offsets are injective even if the interval wraps at a type limit.
        using Unsigned = std::make_unsigned_t<Key>;
        const auto base = static_cast<Unsigned>(inorder.front()) - static_cast<Unsigned>(n - 1);
        const auto offset = [base](Key key){ return static_cast<Unsigned>(key) - base; };
        std::vector<int> positions(preorder.size() * 2 - 1, -1);
        int i = 0;
        for(; i < n; ++i){
            const auto index = offset(inorder[i]);
            if(index >= positions.size()) break;
            if(positions[index] != -1) return false;
            positions[index] = i;
        }
        if(i == n){
            return visit([&](Key key){
                const auto index = offset(key);
                return index < positions.size() ? positions[index] : -1;
            });
        }
    }

    std::unordered_map<Key, int, Hash, KeyEqual> positions(0, hash, equal);
    positions.reserve(preorder.size());
    for(int i = 0; i < n; ++i){
        if(!positions.emplace(inorder[i], i).second) return false;
    }
    return visit([&](const Key& key){
        const auto it = positions.find(key);
        return it == positions.end() ? -1 : it->second;
    });
}

}  // namespace binary_tree_traversal_reconstruction_detail

template<
    int MAX_SIZE = -1,
    class Key,
    class Hash = std::hash<Key>,
    class KeyEqual = std::equal_to<Key>
>
BinaryTreeTraversalResult<MAX_SIZE> reconstruct_binary_tree_traversals(
    const std::vector<Key>& preorder,
    const std::vector<Key>& inorder,
    const std::vector<Key>& postorder,
    Hash hash = Hash(),
    KeyEqual equal = KeyEqual()
){
    BinaryTreeTraversalResult<MAX_SIZE> result;
    result.valid = binary_tree_traversal_reconstruction_detail::check<MAX_SIZE>(
        preorder, inorder, postorder, hash, equal, &result
    );
    return result;
}

template<
    int MAX_SIZE = -1,
    class Key,
    class Hash = std::hash<Key>,
    class KeyEqual = std::equal_to<Key>
>
bool binary_tree_traversals_compatible(
    const std::vector<Key>& preorder,
    const std::vector<Key>& inorder,
    const std::vector<Key>& postorder,
    Hash hash = Hash(),
    KeyEqual equal = KeyEqual()
){
    return binary_tree_traversal_reconstruction_detail::check<MAX_SIZE>(
        preorder, inorder, postorder, hash, equal, nullptr
    );
}

#endif  // CPPLIB_SRC_ALGORITHM_TREE_CONSTRUCTION_BINARY_TREE_TRAVERSAL_RECONSTRUCTION_HPP_INCLUDED
