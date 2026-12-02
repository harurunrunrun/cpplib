#ifndef CPPLIB_SRC_STRUCTURE_DSU_PERSISTENT_PERSISTENT_DSU_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_DSU_PERSISTENT_PERSISTENT_DSU_HPP_INCLUDED

#include <array>
#include "../../array/static_or_vector.hpp"
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <utility>

template<int MAX_SIZE = -1, int MAX_VERSION = -1>
struct PersistentDSU{
    static_assert(MAX_SIZE == -1 || MAX_SIZE > 0);
    static_assert(MAX_VERSION >= -1);
    static_assert(MAX_VERSION < std::numeric_limits<int>::max());

private:
    static constexpr int height = []{
        std::size_t width = 1;
        int h = 0;
        while(width < static_cast<std::size_t>(MAX_SIZE < 0 ? 0 : MAX_SIZE)){
            width <<= 1;
            h++;
        }
        return h;
    }();

    static constexpr std::size_t nodes_per_update =
        static_cast<std::size_t>(height) + 1;

    static_assert(
        MAX_VERSION < 0 || static_cast<std::size_t>(MAX_VERSION) <=
        std::numeric_limits<std::size_t>::max() / 2 / nodes_per_update
    );

    static constexpr std::size_t node_capacity =
        static_cast<std::size_t>(MAX_VERSION) * 2 * nodes_per_update;

    static_assert(
        MAX_SIZE < 0 || MAX_VERSION < 0 || node_capacity <= static_cast<std::size_t>(std::numeric_limits<int>::max())
    );

    struct Node{
        int left;
        int right;
        // At a leaf, left stores the parent or negative component size.
    };

    struct Update{
        int index;
        int value;
    };

    int _n = 0;
    int version_count = 1;
    int node_count = 0;

    cpplib_detail::StaticOrVector<int, (MAX_VERSION < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_VERSION) + 1)> root;
    cpplib_detail::StaticOrVector<int, (MAX_VERSION < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_VERSION) + 1)> group_count;
    cpplib_detail::StaticOrVector<Node, (MAX_SIZE < 0 || MAX_VERSION < 0 ? -1 : static_cast<std::ptrdiff_t>(node_capacity))> nodes;

    void check_vertex(int v, const char* message) const{
        if(v < 0 || _n <= v)[[unlikely]] throw std::runtime_error(message);
    }

    void check_version(int version, const char* message) const{
        if(version < 0 || version_count <= version)[[unlikely]]{
            throw std::runtime_error(message);
        }
    }

    int new_node(int source){
        if(node_count == std::numeric_limits<int>::max() || (MAX_SIZE >= 0 && MAX_VERSION >= 0 && static_cast<std::size_t>(node_count) >= node_capacity))[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: node capacity exceeded (set)."
            );
        }

        const Node copy = source == -1 ? Node{-1, -1} : nodes[source];
        nodes.ensure(static_cast<std::size_t>(node_count) + 1);
        int res = node_count++;
        nodes[res] = copy;
        return res;
    }

    int set_impl(int source, int l, int r, Update update){
        int current = new_node(source);

        if(r - l == 1){
            nodes[current].left = update.value;
            return current;
        }

        int mid = l + (r - l) / 2;
        if(update.index < mid){
            nodes[current].left = set_impl(nodes[current].left, l, mid, update);
        }else{
            nodes[current].right = set_impl(nodes[current].right, mid, r, update);
        }
        return current;
    }

    int set_pair(int source, int l, int r, Update first, Update second){
        const int current = new_node(source);
        const int mid = l + (r - l) / 2;
        if(second.index < mid){
            nodes[current].left = set_pair(nodes[current].left, l, mid, first, second);
        }else if(first.index >= mid){
            nodes[current].right = set_pair(nodes[current].right, mid, r, first, second);
        }else{
            nodes[current].left = set_impl(nodes[current].left, l, mid, first);
            nodes[current].right = set_impl(nodes[current].right, mid, r, second);
        }
        return current;
    }

    int get_value(int source_root, int k) const{
        int current = source_root;
        int l = 0;
        int r = MAX_SIZE < 0 ? _n : MAX_SIZE;

        while(current != -1 && r - l > 1){
            int mid = l + (r - l) / 2;
            if(k < mid){
                current = nodes[current].left;
                r = mid;
            }else{
                current = nodes[current].right;
                l = mid;
            }
        }

        if(current == -1) return -1;
        return nodes[current].left;
    }

    std::pair<int, int> leader_and_size(int source_root, int v) const{
        while(true){
            int p = get_value(source_root, v);
            if(p < 0) return {v, -p};
            v = p;
        }
    }

    int append_version(int source_root, int groups, const char* message){
        if(version_count == std::numeric_limits<int>::max() || (MAX_VERSION >= 0 && version_count > MAX_VERSION))[[unlikely]]{
            throw std::runtime_error(message);
        }

        root.ensure(static_cast<std::size_t>(version_count) + 1);
        group_count.ensure(static_cast<std::size_t>(version_count) + 1);
        int res = version_count++;
        root[res] = source_root;
        group_count[res] = groups;
        return res;
    }

    void check_version_capacity(const char* message) const{
        if(version_count == std::numeric_limits<int>::max() || (MAX_VERSION >= 0 && version_count > MAX_VERSION))[[unlikely]]{
            throw std::runtime_error(message);
        }
    }

public:
    explicit PersistentDSU(int n = (MAX_SIZE < 0 ? 0 : MAX_SIZE)): _n(n){
        if(n < 0 || (MAX_SIZE >= 0 && MAX_SIZE < n))[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: range violation (constructor)."
            );
        }
        root.ensure(1);
        group_count.ensure(1);
        root.fill(-1);
        group_count.fill(0);
        group_count[0] = _n;
    }

    int size() const{ return _n; }
    int versions() const{ return version_count; }
    int latest_version() const{ return version_count - 1; }
    int nodes_used() const{ return node_count; }

    int groups(int version) const{
        check_version(version, "library assertion fault: range violation (groups).");
        return group_count[version];
    }

    int leader(int version, int v) const{
        check_version(version, "library assertion fault: range violation (leader).");
        check_vertex(v, "library assertion fault: range violation (leader).");
        return leader_and_size(root[version], v).first;
    }

    bool same(int version, int u, int v) const{
        check_version(version, "library assertion fault: range violation (same).");
        check_vertex(u, "library assertion fault: range violation (same).");
        check_vertex(v, "library assertion fault: range violation (same).");
        int source_root = root[version];
        return u == v || leader_and_size(source_root, u).first == leader_and_size(source_root, v).first;
    }

    int component_size(int version, int v) const{
        check_version(
            version,
            "library assertion fault: range violation (component_size)."
        );
        check_vertex(
            v,
            "library assertion fault: range violation (component_size)."
        );
        return leader_and_size(root[version], v).second;
    }

    int fork(int version){
        check_version(version, "library assertion fault: range violation (fork).");
        return append_version(
            root[version],
            group_count[version],
            "library assertion fault: version capacity exceeded (fork)."
        );
    }

    int merge(int version, int u, int v){
        check_version(version, "library assertion fault: range violation (merge).");
        check_vertex(u, "library assertion fault: range violation (merge).");
        check_vertex(v, "library assertion fault: range violation (merge).");
        check_version_capacity(
            "library assertion fault: version capacity exceeded (merge)."
        );

        int source_root = root[version];
        auto [first_root, first_size] = leader_and_size(source_root, u);
        auto [second_root, second_size] = leader_and_size(source_root, v);

        if(first_root == second_root){
            return append_version(
                source_root,
                group_count[version],
                "library assertion fault: version capacity exceeded (merge)."
            );
        }

        if(first_size < second_size) std::swap(first_root, second_root);
        Update first{first_root, -(first_size + second_size)};
        Update second{second_root, first_root};
        if(first.index > second.index) std::swap(first, second);

        int node_snapshot = node_count;
        try{
            const int new_root = set_pair(source_root, 0, MAX_SIZE < 0 ? _n : MAX_SIZE, first, second);
            return append_version(
                new_root, group_count[version] - 1,
                "library assertion fault: version capacity exceeded (merge)."
            );
        }catch(...){
            node_count = node_snapshot;
            throw;
        }

    }
};

#endif  // CPPLIB_SRC_STRUCTURE_DSU_PERSISTENT_PERSISTENT_DSU_HPP_INCLUDED
