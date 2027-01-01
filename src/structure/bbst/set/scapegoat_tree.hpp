#ifndef CPPLIB_SRC_STRUCTURE_BBST_SET_SCAPEGOAT_TREE_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_BBST_SET_SCAPEGOAT_TREE_HPP_INCLUDED

#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <utility>

template<class Key, class Compare = std::less<Key>>
class ScapegoatTree {
    struct Node {
        Key key;
        std::size_t size = 1;
        std::unique_ptr<Node> left;
        std::unique_ptr<Node> right;
        explicit Node(Key key_) : key(std::move(key_)) {}
    };
    std::unique_ptr<Node> root_;
    Compare compare_;
    static constexpr std::size_t ALPHA_NUMERATOR = 3;
    static constexpr std::size_t ALPHA_DENOMINATOR = 4;

    static std::size_t size_of(const std::unique_ptr<Node>& node) {
        return node ? node->size : 0;
    }

    // Prepend the subtree in sorted order, using right links as a list.
    static void flatten(std::unique_ptr<Node> node, std::unique_ptr<Node>& head) {
        while (node) {
            if (node->right) flatten(std::move(node->right), head);
            auto left = std::move(node->left);
            node->right = std::move(head);
            head = std::move(node);
            node = std::move(left);
        }
    }
    // Consume exactly count entries, leaving head at the next subtree.
    static std::unique_ptr<Node> build(std::unique_ptr<Node>& head, std::size_t count) {
        const std::size_t middle = count / 2;
        auto left = middle ? build(head, middle) : nullptr;
        auto node = std::move(head);
        head = std::move(node->right);
        node->left = std::move(left);
        const std::size_t remaining = count - middle - 1;
        if (remaining) node->right = build(head, remaining);
        node->size = count;
        return node;
    }
    static void rebuild(std::unique_ptr<Node>& node) {
        const std::size_t count = node->size;
        std::unique_ptr<Node> head;
        flatten(std::move(node), head);
        node = build(head, count);
    }
    static bool too_large(std::size_t child, std::size_t total) {
        return child * ALPHA_DENOMINATOR > total * ALPHA_NUMERATOR;
    }
    bool insert_impl(std::unique_ptr<Node>& node, const Key& key) {
        if (!node) {
            node = std::make_unique<Node>(key);
            return true;
        }
        const bool left = static_cast<bool>(compare_(key, node->key));
        if (!left && !compare_(node->key, key)) return false;
        auto& child = left ? node->left : node->right;
        if (!insert_impl(child, key)) return false;
        // Only the child that grew can exceed the balance threshold.
        ++node->size;
        if (too_large(child->size, node->size)) rebuild(node);
        return true;
    }
    static void after_erase(std::unique_ptr<Node>& node, std::size_t changed_size) {
        // Only the unchanged child can now be too large.
        --node->size;
        if (too_large(node->size - 1 - changed_size, node->size)) rebuild(node);
    }
    static Key extract_min(std::unique_ptr<Node>& node) {
        if (!node->left) {
            Key result = std::move(node->key);
            auto right = std::move(node->right);
            node = std::move(right);
            return result;
        }
        Key result = extract_min(node->left);
        after_erase(node, size_of(node->left));
        return result;
    }
    bool erase_impl(std::unique_ptr<Node>& node, const Key& key) {
        if (!node) return false;
        if (compare_(key, node->key)) {
            if (!erase_impl(node->left, key)) return false;
            after_erase(node, size_of(node->left));
        } else if (compare_(node->key, key)) {
            if (!erase_impl(node->right, key)) return false;
            after_erase(node, size_of(node->right));
        } else if (!node->left || !node->right) {
            auto child = node->left ? std::move(node->left) : std::move(node->right);
            node = std::move(child);
        } else {
            node->key = extract_min(node->right);
            after_erase(node, size_of(node->right));
        }
        return true;
    }

public:
    ScapegoatTree() = default;
    explicit ScapegoatTree(Compare compare) : compare_(std::move(compare)) {}
    [[nodiscard]] bool empty() const noexcept { return !root_; }
    [[nodiscard]] std::size_t size() const noexcept { return size_of(root_); }
    [[nodiscard]] bool contains(const Key& key) const {
        const Node* node = root_.get();
        while (node) {
            if (compare_(key, node->key)) node = node->left.get();
            else if (compare_(node->key, key)) node = node->right.get();
            else return true;
        }
        return false;
    }
    bool insert(const Key& key) { return insert_impl(root_, key); }
    bool erase(const Key& key) { return erase_impl(root_, key); }
    [[nodiscard]] std::optional<Key> lower_bound(const Key& key) const {
        const Node* node = root_.get();
        const Node* candidate = nullptr;
        while (node) {
            if (!compare_(node->key, key)) {
                candidate = node;
                node = node->left.get();
            } else node = node->right.get();
        }
        return candidate ? std::optional<Key>(candidate->key) : std::nullopt;
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_BBST_SET_SCAPEGOAT_TREE_HPP_INCLUDED
