#ifndef CPPLIB_SRC_STRUCTURE_SEGTREE_ROLLBACK_ROLLBACK_DYNAMIC_SEGTREE_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_SEGTREE_ROLLBACK_ROLLBACK_DYNAMIC_SEGTREE_HPP_INCLUDED
#include <limits>
#include "../../array/static_or_vector.hpp"
#include "../detail/dynamic_segtree_traversal.hpp"

#include <array>
#include <cstddef>
#include <functional>
#include <optional>
#include <stdexcept>
#include <type_traits>

#include "../../types/monoid/monoid.hpp"

template<auto Monoid, long long MAX_SIZE = -1, int MAX_NODES = -1, int MAX_CHANGES = -1>
struct RollbackDynamicSegtree{
    static_assert(0 < MAX_SIZE && MAX_SIZE < 0x3FFFFFFFFFFFFFFFLL);
    static_assert(MAX_NODES >= 0 && MAX_CHANGES >= 0);
    using S = typename std::remove_cvref_t<decltype(Monoid)>::S;
    using Snapshot = int;

private:
    struct Node{
        int left = -1;
        int right = -1;
        S value;
        explicit Node(const S& value_): value(value_){}
    };
    std::array<std::optional<Node>, MAX_NODES> nodes;
    std::array<int, MAX_CHANGES> changed_node{};
    std::array<std::optional<S>, MAX_CHANGES> old_value;
    std::array<int, MAX_CHANGES> operation_change_snapshot{};
    std::array<int, MAX_CHANGES> operation_node_snapshot{};
    std::array<int, MAX_CHANGES> operation_old_root{};
    std::array<int, MAX_CHANGES> operation_link_parent{};
    std::array<char, MAX_CHANGES> operation_link_right{};
    int root = -1;
    int node_count = 0;
    int change_count = 0;
    int operation_count = 0;

    int new_node(){
        const int result = node_count++;
        nodes[static_cast<std::size_t>(result)].emplace(Monoid.e());
        return result;
    }
    int left_of(int node) const{ return node == -1 ? -1 : nodes[static_cast<std::size_t>(node)]->left; }
    int right_of(int node) const{ return node == -1 ? -1 : nodes[static_cast<std::size_t>(node)]->right; }
    S value_of(int node) const{ return node == -1 ? Monoid.e() : nodes[static_cast<std::size_t>(node)]->value; }

    void write(int node, const S& value){
        changed_node[static_cast<std::size_t>(change_count)] = node;
        old_value[static_cast<std::size_t>(change_count)].emplace(nodes[static_cast<std::size_t>(node)]->value);
        ++change_count;
        nodes[static_cast<std::size_t>(node)]->value = value;
    }
    void restore_changes(int snapshot){
        while(snapshot < change_count){
            const int change = --change_count;
            nodes[static_cast<std::size_t>(changed_node[static_cast<std::size_t>(change)])]->value = *old_value[static_cast<std::size_t>(change)];
            old_value[static_cast<std::size_t>(change)].reset();
        }
    }
    void reset_nodes(int snapshot){
        while(snapshot < node_count) nodes[static_cast<std::size_t>(--node_count)].reset();
    }
    void undo_one(){
        const int operation = --operation_count;
        restore_changes(operation_change_snapshot[static_cast<std::size_t>(operation)]);
        const int parent = operation_link_parent[static_cast<std::size_t>(operation)];
        if(parent != -1){
            if(operation_link_right[static_cast<std::size_t>(operation)]) nodes[static_cast<std::size_t>(parent)]->right = -1;
            else nodes[static_cast<std::size_t>(parent)]->left = -1;
        }
        root = operation_old_root[static_cast<std::size_t>(operation)];
        reset_nodes(operation_node_snapshot[static_cast<std::size_t>(operation)]);
    }

public:
    RollbackDynamicSegtree() = default;
    RollbackDynamicSegtree(const RollbackDynamicSegtree&) = delete;
    RollbackDynamicSegtree& operator=(const RollbackDynamicSegtree&) = delete;

    int history_size() const{ return operation_count; }
    int nodes_used() const{ return node_count; }
    int changes_used() const{ return change_count; }
    bool can_undo() const{ return operation_count != 0; }

    void set(long long index, const S& value){
        if(index < 0 || MAX_SIZE <= index)[[unlikely]] throw std::runtime_error("library assertion fault: range violation (set).");
        cpplib_detail::DynamicSegtreePath path(nodes, root, MAX_SIZE, index);
        if(static_cast<long long>(node_count) + path.missing > MAX_NODES)[[unlikely]] throw std::runtime_error("library assertion fault: node capacity exceeded (set).");
        if(static_cast<long long>(change_count) + path.size > MAX_CHANGES || operation_count == MAX_CHANGES)[[unlikely]] throw std::runtime_error("library assertion fault: history capacity exceeded (set).");

        const int node_snapshot = node_count;
        const int change_snapshot = change_count;
        const int old_root_snapshot = root;
        int linked_parent = -1;
        bool linked_right = false;
        try{
            // 未生成の接尾部分だけを作り、既存の木との接続点を記録する。
            const int first = path.size - path.missing;
            for(int i = first; i < path.size; ++i){
                const int child = path.nodes[i] = new_node();
                if(i == 0){
                    root = child;
                    continue;
                }
                const int parent = path.nodes[i - 1];
                if(i == first){
                    linked_parent = parent;
                    linked_right = path.right[i - 1];
                }
                if(path.right[i - 1]) nodes[parent]->right = child;
                else nodes[parent]->left = child;
            }
            write(path.nodes[path.size - 1], value);
            for(int position = path.size - 2; position >= 0; --position){
                const int node = path.nodes[position];
                write(node, Monoid.op(value_of(left_of(node)), value_of(right_of(node))));
            }
        }catch(...){
            restore_changes(change_snapshot);
            if(linked_parent != -1){
                if(linked_right) nodes[static_cast<std::size_t>(linked_parent)]->right = -1;
                else nodes[static_cast<std::size_t>(linked_parent)]->left = -1;
            }
            root = old_root_snapshot;
            reset_nodes(node_snapshot);
            throw;
        }
        const int operation = operation_count++;
        operation_change_snapshot[static_cast<std::size_t>(operation)] = change_snapshot;
        operation_node_snapshot[static_cast<std::size_t>(operation)] = node_snapshot;
        operation_old_root[static_cast<std::size_t>(operation)] = old_root_snapshot;
        operation_link_parent[static_cast<std::size_t>(operation)] = linked_parent;
        operation_link_right[static_cast<std::size_t>(operation)] = static_cast<char>(linked_right);
    }

    S get(long long index) const{
        if(index < 0 || MAX_SIZE <= index)[[unlikely]] throw std::runtime_error("library assertion fault: range violation (get).");
        int node = root;
        long long left = 0, right = MAX_SIZE;
        while(node != -1 && right - left > 1){
            const long long middle = left + (right - left) / 2;
            if(index < middle){ node = left_of(node); right = middle; }
            else{ node = right_of(node); left = middle; }
        }
        return value_of(node);
    }
    S prod(long long left, long long right) const{
        if(left < 0 || right < left || MAX_SIZE < right)[[unlikely]] throw std::runtime_error("library assertion fault: range violation (prod).");
        if(left == right) return Monoid.e();
        return cpplib_detail::DynamicSegtreeQuery<Monoid>::prod(
            nodes, root, 0, MAX_SIZE, left, right
        );
    }
    S all_prod() const{ return value_of(root); }

    long long max_right(long long left, auto predicate, auto&&... args) const{
        if(left < 0 || MAX_SIZE < left)[[unlikely]] throw std::runtime_error("library assertion fault: range violation (max_right).");
        S sum = Monoid.e();
        if(!std::invoke(predicate, sum, args...))[[unlikely]] throw std::runtime_error("library assertion fault: f(e) must be true (max_right).");
        if(left == MAX_SIZE) return MAX_SIZE;
        long long result = cpplib_detail::DynamicSegtreeQuery<Monoid>::max_right(
            nodes, root, 0, MAX_SIZE, left, sum, predicate, args...
        );
        return result == -1 ? MAX_SIZE : result;
    }
    long long min_left(long long right, auto predicate, auto&&... args) const{
        if(right < 0 || MAX_SIZE < right)[[unlikely]] throw std::runtime_error("library assertion fault: range violation (min_left).");
        S sum = Monoid.e();
        if(!std::invoke(predicate, sum, args...))[[unlikely]] throw std::runtime_error("library assertion fault: f(e) must be true (min_left).");
        if(right == 0) return 0;
        long long result = cpplib_detail::DynamicSegtreeQuery<Monoid>::min_left(
            nodes, root, 0, MAX_SIZE, right, sum, predicate, args...
        );
        return result == -1 ? 0 : result;
    }

    Snapshot snapshot() const{ return operation_count; }
    void undo(){
        if(!can_undo())[[unlikely]] throw std::runtime_error("library assertion fault: undo history is empty (undo).");
        undo_one();
    }
    void rollback(Snapshot target){
        if(target < 0 || operation_count < target)[[unlikely]] throw std::runtime_error("library assertion fault: range violation (rollback).");
        while(target < operation_count) undo_one();
    }
};

// Capacity omitted: vectors grow with live nodes, versions and history.
template<auto Monoid>
struct RollbackDynamicSegtree<Monoid, -1, -1, -1> {
    long long MAX_SIZE = 0;
    static constexpr int MAX_NODES = (std::numeric_limits<int>::max() - 1);
    static constexpr int MAX_CHANGES = (std::numeric_limits<int>::max() - 1);

    void initialize_storage(long long n){
        if(n < 0 || n >= 0x3fffffffffffffffLL) throw std::length_error("segment tree shape");
        MAX_SIZE = n;
    }

    using S = typename std::remove_cvref_t<decltype(Monoid)>::S;
    using Snapshot = int;

private:
    struct Node{
        int left = -1;
        int right = -1;
        S value;
        explicit Node(const S& value_): value(value_){}
    };
    cpplib_detail::StaticOrVector<std::optional<Node>, -1> nodes;
    cpplib_detail::StaticOrVector<int, -1> changed_node{};
    cpplib_detail::StaticOrVector<std::optional<S>, -1> old_value;
    cpplib_detail::StaticOrVector<int, -1> operation_change_snapshot{};
    cpplib_detail::StaticOrVector<int, -1> operation_node_snapshot{};
    cpplib_detail::StaticOrVector<int, -1> operation_old_root{};
    cpplib_detail::StaticOrVector<int, -1> operation_link_parent{};
    cpplib_detail::StaticOrVector<char, -1> operation_link_right{};
    int root = -1;
    int node_count = 0;
    int change_count = 0;
    int operation_count = 0;

    int new_node(){
        const int result = node_count++;
        nodes[static_cast<std::size_t>(result)].emplace(Monoid.e());
        return result;
    }
    int left_of(int node) const{ return node == -1 ? -1 : nodes[static_cast<std::size_t>(node)]->left; }
    int right_of(int node) const{ return node == -1 ? -1 : nodes[static_cast<std::size_t>(node)]->right; }
    S value_of(int node) const{ return node == -1 ? Monoid.e() : nodes[static_cast<std::size_t>(node)]->value; }

    void write(int node, const S& value){
        changed_node[static_cast<std::size_t>(change_count)] = node;
        old_value[static_cast<std::size_t>(change_count)].emplace(nodes[static_cast<std::size_t>(node)]->value);
        ++change_count;
        nodes[static_cast<std::size_t>(node)]->value = value;
    }
    void restore_changes(int snapshot){
        while(snapshot < change_count){
            const int change = --change_count;
            nodes[static_cast<std::size_t>(changed_node[static_cast<std::size_t>(change)])]->value = *old_value[static_cast<std::size_t>(change)];
            old_value[static_cast<std::size_t>(change)].reset();
        }
    }
    void reset_nodes(int snapshot){
        while(snapshot < node_count) nodes[static_cast<std::size_t>(--node_count)].reset();
    }
    void undo_one(){
        const int operation = --operation_count;
        restore_changes(operation_change_snapshot[static_cast<std::size_t>(operation)]);
        const int parent = operation_link_parent[static_cast<std::size_t>(operation)];
        if(parent != -1){
            if(operation_link_right[static_cast<std::size_t>(operation)]) nodes[static_cast<std::size_t>(parent)]->right = -1;
            else nodes[static_cast<std::size_t>(parent)]->left = -1;
        }
        root = operation_old_root[static_cast<std::size_t>(operation)];
        reset_nodes(operation_node_snapshot[static_cast<std::size_t>(operation)]);
    }

public:
    explicit RollbackDynamicSegtree(long long n = 0){ initialize_storage(n); }
    RollbackDynamicSegtree(const RollbackDynamicSegtree&) = delete;
    RollbackDynamicSegtree& operator=(const RollbackDynamicSegtree&) = delete;

    int history_size() const{ return operation_count; }
    int nodes_used() const{ return node_count; }
    int changes_used() const{ return change_count; }
    bool can_undo() const{ return operation_count != 0; }

    void set(long long index, const S& value){
        operation_change_snapshot.ensure(static_cast<std::size_t>(operation_count) + 1);
        operation_node_snapshot.ensure(static_cast<std::size_t>(operation_count) + 1);
        operation_old_root.ensure(static_cast<std::size_t>(operation_count) + 1);
        operation_link_parent.ensure(static_cast<std::size_t>(operation_count) + 1);
        operation_link_right.ensure(static_cast<std::size_t>(operation_count) + 1);
        if(index < 0 || MAX_SIZE <= index)[[unlikely]] throw std::runtime_error("library assertion fault: range violation (set).");
        cpplib_detail::DynamicSegtreePath path(nodes, root, MAX_SIZE, index);
        if(static_cast<long long>(node_count) + path.missing > MAX_NODES)[[unlikely]] throw std::runtime_error("library assertion fault: node capacity exceeded (set).");
        if(static_cast<long long>(change_count) + path.size > MAX_CHANGES || operation_count == MAX_CHANGES)[[unlikely]] throw std::runtime_error("library assertion fault: history capacity exceeded (set).");

        nodes.ensure(static_cast<std::size_t>(node_count) + path.missing);
        changed_node.ensure(static_cast<std::size_t>(change_count) + path.size);
        old_value.ensure(static_cast<std::size_t>(change_count) + path.size);
        const int node_snapshot = node_count;
        const int change_snapshot = change_count;
        const int old_root_snapshot = root;
        int linked_parent = -1;
        bool linked_right = false;
        try{
            // 未生成の接尾部分だけを作り、既存の木との接続点を記録する。
            const int first = path.size - path.missing;
            for(int i = first; i < path.size; ++i){
                const int child = path.nodes[i] = new_node();
                if(i == 0){
                    root = child;
                    continue;
                }
                const int parent = path.nodes[i - 1];
                if(i == first){
                    linked_parent = parent;
                    linked_right = path.right[i - 1];
                }
                if(path.right[i - 1]) nodes[parent]->right = child;
                else nodes[parent]->left = child;
            }
            write(path.nodes[path.size - 1], value);
            for(int position = path.size - 2; position >= 0; --position){
                const int node = path.nodes[position];
                write(node, Monoid.op(value_of(left_of(node)), value_of(right_of(node))));
            }
        }catch(...){
            restore_changes(change_snapshot);
            if(linked_parent != -1){
                if(linked_right) nodes[static_cast<std::size_t>(linked_parent)]->right = -1;
                else nodes[static_cast<std::size_t>(linked_parent)]->left = -1;
            }
            root = old_root_snapshot;
            reset_nodes(node_snapshot);
            throw;
        }
        const int operation = operation_count++;
        operation_change_snapshot[static_cast<std::size_t>(operation)] = change_snapshot;
        operation_node_snapshot[static_cast<std::size_t>(operation)] = node_snapshot;
        operation_old_root[static_cast<std::size_t>(operation)] = old_root_snapshot;
        operation_link_parent[static_cast<std::size_t>(operation)] = linked_parent;
        operation_link_right[static_cast<std::size_t>(operation)] = static_cast<char>(linked_right);
    }

    S get(long long index) const{
        if(index < 0 || MAX_SIZE <= index)[[unlikely]] throw std::runtime_error("library assertion fault: range violation (get).");
        int node = root;
        long long left = 0, right = MAX_SIZE;
        while(node != -1 && right - left > 1){
            const long long middle = left + (right - left) / 2;
            if(index < middle){ node = left_of(node); right = middle; }
            else{ node = right_of(node); left = middle; }
        }
        return value_of(node);
    }
    S prod(long long left, long long right) const{
        if(left < 0 || right < left || MAX_SIZE < right)[[unlikely]] throw std::runtime_error("library assertion fault: range violation (prod).");
        if(left == right) return Monoid.e();
        return cpplib_detail::DynamicSegtreeQuery<Monoid>::prod(
            nodes, root, 0, MAX_SIZE, left, right
        );
    }
    S all_prod() const{ return value_of(root); }

    long long max_right(long long left, auto predicate, auto&&... args) const{
        if(left < 0 || MAX_SIZE < left)[[unlikely]] throw std::runtime_error("library assertion fault: range violation (max_right).");
        S sum = Monoid.e();
        if(!std::invoke(predicate, sum, args...))[[unlikely]] throw std::runtime_error("library assertion fault: f(e) must be true (max_right).");
        if(left == MAX_SIZE) return MAX_SIZE;
        long long result = cpplib_detail::DynamicSegtreeQuery<Monoid>::max_right(
            nodes, root, 0, MAX_SIZE, left, sum, predicate, args...
        );
        return result == -1 ? MAX_SIZE : result;
    }
    long long min_left(long long right, auto predicate, auto&&... args) const{
        if(right < 0 || MAX_SIZE < right)[[unlikely]] throw std::runtime_error("library assertion fault: range violation (min_left).");
        S sum = Monoid.e();
        if(!std::invoke(predicate, sum, args...))[[unlikely]] throw std::runtime_error("library assertion fault: f(e) must be true (min_left).");
        if(right == 0) return 0;
        long long result = cpplib_detail::DynamicSegtreeQuery<Monoid>::min_left(
            nodes, root, 0, MAX_SIZE, right, sum, predicate, args...
        );
        return result == -1 ? 0 : result;
    }

    Snapshot snapshot() const{ return operation_count; }
    void undo(){
        if(!can_undo())[[unlikely]] throw std::runtime_error("library assertion fault: undo history is empty (undo).");
        undo_one();
    }
    void rollback(Snapshot target){
        if(target < 0 || operation_count < target)[[unlikely]] throw std::runtime_error("library assertion fault: range violation (rollback).");
        while(target < operation_count) undo_one();
    }

};

#endif  // CPPLIB_SRC_STRUCTURE_SEGTREE_ROLLBACK_ROLLBACK_DYNAMIC_SEGTREE_HPP_INCLUDED
