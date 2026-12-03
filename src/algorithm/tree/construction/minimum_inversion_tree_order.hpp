#ifndef CPPLIB_SRC_ALGORITHM_TREE_CONSTRUCTION_MINIMUM_INVERSION_TREE_ORDER_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_TREE_CONSTRUCTION_MINIMUM_INVERSION_TREE_ORDER_HPP_INCLUDED

#include <algorithm>
#include <cstdint>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <vector>

struct MinimumInversionTreeOrderResult{
    std::vector<int> order;
    __int128 cost = 0;
};

namespace minimum_inversion_tree_order_internal{

inline int compare_ratios(__uint128_t a, __uint128_t b, __uint128_t c, __uint128_t d){
    if(b == 0 || d == 0) return (b == 0) - (d == 0);
    int direction = 1;
    for(;;){
        const auto aq = a / b, cq = c / d;
        if(aq != cq) return aq < cq ? -direction : direction;
        a %= b;
        c %= d;
        if(a == 0 || c == 0) return direction * ((a != 0) - (c != 0));
        std::swap(a, b);
        std::swap(c, d);
        direction = -direction;
    }
}

} // namespace minimum_inversion_tree_order_internal

// Minimize sum_{j<i} c[order[i]]*d[order[j]] with parents before children.
inline MinimumInversionTreeOrderResult minimum_inversion_tree_order(
    const std::vector<int>& parent, const std::vector<std::int64_t>& c,
    const std::vector<std::int64_t>& d){
    if(c.size() != parent.size() || d.size() != parent.size()) throw std::invalid_argument("tree order weights size");
    if(parent.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())){
        throw std::length_error("tree order size");
    }
    const int n = static_cast<int>(parent.size());
    MinimumInversionTreeOrderResult result;
    if(n == 0) return result;
    int root = -1;
    __uint128_t total_c = 0, total_d = 0;
    std::vector<int> position(n, -1), next(n, -1);
    for(int v = 0; v < n; ++v){
        if(c[v] < 0 || d[v] < 0) throw std::invalid_argument("negative tree order weight");
        total_c += static_cast<std::uint64_t>(c[v]);
        total_d += static_cast<std::uint64_t>(d[v]);
        if(parent[v] == -1){
            if(root != -1) throw std::invalid_argument("multiple tree order roots");
            root = v;
        }else{
            if(parent[v] < 0 || parent[v] >= n) throw std::out_of_range("tree order parent");
            next[v] = position[parent[v]];
            position[parent[v]] = v;
        }
    }
    if(root == -1) throw std::invalid_argument("missing tree order root");
    {
        std::vector<int> visit;
        visit.reserve(n);
        visit.push_back(root);
        for(std::size_t i = 0; i < visit.size(); ++i){
            for(int v = position[visit[i]]; v != -1; v = next[v]) visit.push_back(v);
        }
        if(visit.size() != parent.size()) throw std::invalid_argument("tree order cycle");
    }
    std::fill(position.begin(), position.end(), -1);
    std::fill(next.begin(), next.end(), -1);

    const auto merge_order = [&]<class Sum>{
        struct Weights{ Sum c, d; };
        std::vector<Weights> weights(n);
        std::vector<int> heap;
        heap.reserve(n - 1);
        for(int v = 0; v < n; ++v){
            weights[v] = {static_cast<Sum>(c[v]), static_cast<Sum>(d[v])};
            if(v != root){
                position[v] = static_cast<int>(heap.size());
                heap.push_back(v);
            }
        }
        const auto higher = [&](int a, int b){
            const auto [ac, ad] = weights[a];
            const auto [bc, bd] = weights[b];
            const bool az = ac == 0 && ad == 0, bz = bc == 0 && bd == 0;
            if(az != bz) return !az;
            if constexpr(sizeof(Sum) <= sizeof(std::uint64_t)){
                const auto x = static_cast<__uint128_t>(ac) * bd;
                const auto y = static_cast<__uint128_t>(bc) * ad;
                return x != y ? x > y : a < b;
            }else{
                const int order = minimum_inversion_tree_order_internal::compare_ratios(ac, ad, bc, bd);
                return order != 0 ? order > 0 : a < b;
            }
        };
        const auto exchange = [&](int first, int second){
            std::swap(heap[first], heap[second]);
            position[heap[first]] = first;
            position[heap[second]] = second;
        };
        const auto down = [&](int i){
            const int size = static_cast<int>(heap.size());
            while(i < size / 2){
                int child = i * 2 + 1;
                if(child + 1 < size && higher(heap[child + 1], heap[child])) ++child;
                if(!higher(heap[child], heap[i])) break;
                exchange(i, child);
                i = child;
            }
        };
        for(int i = static_cast<int>(heap.size()) / 2; i-- > 0;) down(i);

        std::vector<int> uf(n, -1), label(n), tail(n);
        std::iota(label.begin(), label.end(), 0);
        std::iota(tail.begin(), tail.end(), 0);
        const auto find = [&](int v){
            int root = v;
            while(uf[root] >= 0) root = uf[root];
            while(v != root){
                const int previous = uf[v];
                uf[v] = root;
                v = previous;
            }
            return root;
        };
        while(!heap.empty()){
            const int v = heap.front();
            const int last = heap.back();
            heap.pop_back();
            if(!heap.empty()){
                heap.front() = last;
                position[last] = 0;
                down(0);
            }
            int a = find(v), b = find(parent[v]);
            const int p = label[b];
            next[tail[p]] = v;
            tail[p] = tail[v];
            weights[p].c += weights[v].c;
            weights[p].d += weights[v].d;
            if(uf[a] < uf[b]) std::swap(a, b);
            uf[b] += uf[a];
            uf[a] = b;
            label[b] = p;
            if(p != root){
                int i = position[p];
                if(i > 0 && higher(heap[i], heap[(i - 1) / 2])){
                    do{
                        const int parent = (i - 1) / 2;
                        exchange(i, parent);
                        i = parent;
                    }while(i > 0 && higher(heap[i], heap[(i - 1) / 2]));
                }else{
                    down(i);
                }
            }
        }
    };
    if(total_c <= std::numeric_limits<std::uint64_t>::max() &&
       total_d <= std::numeric_limits<std::uint64_t>::max()){
        merge_order.template operator()<std::uint64_t>();
    }else{
        merge_order.template operator()<__uint128_t>();
    }

    constexpr __uint128_t max_cost = (__uint128_t{1} << 127) - 1;
    const bool cost_fits = total_d == 0 || total_c <= max_cost / total_d;
    __uint128_t prefix = 0, cost = 0;
    result.order.reserve(n);
    for(int v = root; v != -1; v = next[v]){
        result.order.push_back(v);
        const auto weight = static_cast<std::uint64_t>(c[v]);
        if(!cost_fits && weight != 0 && prefix > (max_cost - cost) / weight){
            throw std::overflow_error("tree order cost exceeds int128 range");
        }
        cost += prefix * weight;
        prefix += static_cast<std::uint64_t>(d[v]);
    }
    result.cost = static_cast<__int128>(cost);
    return result;
}

inline MinimumInversionTreeOrderResult minimum_inversion_forest_order(
    const std::vector<int>& parent, const std::vector<std::int64_t>& c,
    const std::vector<std::int64_t>& d){
    if(c.size() != parent.size() || d.size() != parent.size()) throw std::invalid_argument("forest order weights size");
    std::vector<int> augmented_parent(parent.size()+1, -1);
    std::vector<std::int64_t> augmented_c(c.size()+1), augmented_d(d.size()+1);
    for(int v=0;v<static_cast<int>(parent.size());++v){
        if(parent[v] < -1 || parent[v] >= static_cast<int>(parent.size())) throw std::out_of_range("forest order parent");
        augmented_parent[v+1]=parent[v]+1; augmented_c[v+1]=c[v]; augmented_d[v+1]=d[v];
    }
    auto result=minimum_inversion_tree_order(augmented_parent,augmented_c,augmented_d);
    result.order.erase(result.order.begin());
    for(int& v:result.order)--v;
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_TREE_CONSTRUCTION_MINIMUM_INVERSION_TREE_ORDER_HPP_INCLUDED
