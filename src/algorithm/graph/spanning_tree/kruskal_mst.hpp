#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_SPANNING_TREE_KRUSKAL_MST_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_SPANNING_TREE_KRUSKAL_MST_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <type_traits>
#include <vector>

template<class T>
struct KruskalEdge{
    int from;
    int to;
    T cost;
};

template<class T>
struct KruskalMstResult{
    T cost;
    std::vector<int> edge_ids;
    bool connected;
};

namespace kruskal_mst_internal{

struct Dsu{
    std::vector<int> parent;
    std::vector<int> size;

    explicit Dsu(int n): parent(static_cast<std::size_t>(n)), size(static_cast<std::size_t>(n), 1){
        std::iota(parent.begin(), parent.end(), 0);
    }

    int leader(int x){
        while(parent[static_cast<std::size_t>(x)] != x){
            x = parent[static_cast<std::size_t>(x)] =
                parent[static_cast<std::size_t>(parent[static_cast<std::size_t>(x)])];
        }
        return x;
    }

    bool merge(int a, int b){
        a = leader(a);
        b = leader(b);
        if(a == b) return false;
        if(size[static_cast<std::size_t>(a)] < size[static_cast<std::size_t>(b)]) std::swap(a, b);
        parent[static_cast<std::size_t>(b)] = a;
        size[static_cast<std::size_t>(a)] += size[static_cast<std::size_t>(b)];
        return true;
    }
};

template<class T>
bool radix_order(const std::vector<KruskalEdge<T>>& edges, std::vector<int>& order){
    const auto less_cost = [](const auto& a, const auto& b){ return a.cost < b.cost; };
    if(std::is_sorted(edges.begin(), edges.end(), less_cost)) return true;

    using U = std::make_unsigned_t<T>;
    const auto [minimum, maximum] = std::minmax_element(edges.begin(), edges.end(), less_cost);
    const U base = static_cast<U>(minimum->cost);
    const U range = static_cast<U>(static_cast<U>(maximum->cost) - base);
    const int width = std::bit_width(range);
    if(width > 32 && order.size() < 4096) return false;

    // An unsigned offset from the minimum preserves signed order.
    std::vector<U> keys;
    keys.reserve(edges.size());
    for(const auto& edge: edges){
        keys.push_back(static_cast<U>(static_cast<U>(edge.cost) - base));
    }

    std::vector<int> scratch(order.size());
    for(int shift = 0; shift < width; shift += 8){
        std::array<std::size_t, 256> position{};
        for(U key: keys) ++position[(key >> shift) & 255U];
        if(position[0] == order.size()) continue;
        std::size_t start = 0;
        for(auto& count: position){
            const std::size_t next = start + count;
            count = start;
            start = next;
        }
        for(int id: order){
            const auto digit = (keys[static_cast<std::size_t>(id)] >> shift) & 255U;
            scratch[position[digit]++] = id;
        }
        order.swap(scratch);
    }
    return true;
}

template<class T>
void sort_edges(const std::vector<KruskalEdge<T>>& edges, std::vector<int>& order){
    if constexpr(std::is_integral_v<T> && !std::is_same_v<T, bool>){
        if(order.size() >= 1024 && radix_order(edges, order)) return;
    }
    std::stable_sort(order.begin(), order.end(), [&](int a, int b){
        return edges[static_cast<std::size_t>(a)].cost < edges[static_cast<std::size_t>(b)].cost;
    });
}

template<class T, class Select>
bool select_forest(int n, const std::vector<KruskalEdge<T>>& edges, Select select){
    if(n < 0)[[unlikely]]{
        throw std::runtime_error("library assertion fault: range violation (kruskal_mst).");
    }
    for(const auto& e: edges){
        if(e.from < 0 || n <= e.from || e.to < 0 || n <= e.to)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (kruskal_mst).");
        }
    }
    if(n <= 1) return true;
    if(edges.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))[[unlikely]]{
        throw std::length_error("kruskal_mst edge indices exceed int range");
    }

    std::vector<int> order(edges.size());
    std::iota(order.begin(), order.end(), 0);
    sort_edges(edges, order);

    Dsu dsu(n);
    int selected = 0;
    for(int id: order){
        const auto& e = edges[static_cast<std::size_t>(id)];
        if(dsu.merge(e.from, e.to)){
            select(id, e.cost);
            if(++selected == n - 1) return true;
        }
    }
    return false;
}

} // namespace kruskal_mst_internal

template<class T>
KruskalMstResult<T> kruskal_mst(int n, const std::vector<KruskalEdge<T>>& edges){
    KruskalMstResult<T> result{T(0), {}, false};
    result.connected = kruskal_mst_internal::select_forest(n, edges, [&](int id, const T& cost){
        result.cost += cost;
        result.edge_ids.push_back(id);
    });
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_SPANNING_TREE_KRUSKAL_MST_HPP_INCLUDED
