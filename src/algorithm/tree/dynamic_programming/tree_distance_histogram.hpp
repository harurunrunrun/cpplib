#ifndef CPPLIB_SRC_ALGORITHM_TREE_DYNAMIC_PROGRAMMING_TREE_DISTANCE_HISTOGRAM_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_TREE_DYNAMIC_PROGRAMMING_TREE_DISTANCE_HISTOGRAM_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <tuple>
#include <utility>
#include <vector>

#include "../../fft/transform/convolution_mod_2_64.hpp"
#include "../decomposition/tree_centroid.hpp"

namespace tree_distance_histogram_detail{

template<class T, class Convolve>
std::vector<T> pair_sums(
    const std::vector<T>& mass, const std::vector<std::pair<int, int>>& edges,
    Convolve convolve
){
    const int n = static_cast<int>(mass.size());
    if(static_cast<int>(edges.size()) != (n ? n - 1 : 0)){
        throw std::invalid_argument("distance histogram tree size");
    }
    std::vector<T> answer(n);
    if(n == 0) return answer;
    std::vector<std::vector<int>> graph(n);
    for(auto [u, v]: edges){
        if(u < 0 || u >= n || v < 0 || v >= n) throw std::out_of_range("distance histogram edge");
        graph[u].push_back(v);
        graph[v].push_back(u);
    }
    std::vector<int> parent(n, -2), order{0};
    order.reserve(n);
    parent[0] = -1;
    for(std::size_t i = 0; i < order.size(); ++i){
        const int v = order[i];
        for(int u: graph[v]){
            if(u == parent[v]) continue;
            if(parent[u] != -2) throw std::invalid_argument("distance histogram cycle");
            parent[u] = v;
            order.push_back(u);
        }
    }
    if(static_cast<int>(order.size()) != n) throw std::invalid_argument("disconnected distance histogram tree");

    struct Branch{ std::size_t offset, length; };
    std::vector<char> removed(n);
    std::vector<int> subtree(n), pending{0};
    std::vector<std::tuple<int, int, std::size_t>> stack;
    std::vector<T> levels, accumulated;
    std::vector<Branch> branches;
    while(!pending.empty()){
        const int start = pending.back();
        pending.pop_back();
        order.clear();
        order.push_back(start);
        parent[start] = -1;
        for(std::size_t i = 0; i < order.size(); ++i){
            const int v = order[i];
            subtree[v] = 1;
            for(int u: graph[v]){
                if(removed[u] || u == parent[v]) continue;
                parent[u] = v;
                order.push_back(u);
            }
        }
        const int centroid = tree_centroid_detail::find_rooted_centroids(order, parent, subtree).first;
        removed[centroid] = true;

        levels.clear();
        branches.clear();
        for(int neighbor: graph[centroid]){
            if(removed[neighbor]) continue;
            pending.push_back(neighbor);
            const auto offset = levels.size();
            stack.emplace_back(neighbor, centroid, 0);
            while(!stack.empty()){
                const auto [v, p, distance] = stack.back();
                stack.pop_back();
                const auto index = offset + distance;
                if(index >= levels.size()) levels.resize(index + 1);
                levels[index] += mass[v];
                for(int u: graph[v]){
                    if(!removed[u] && u != p) stack.emplace_back(u, v, distance + 1);
                }
            }
            branches.push_back({offset, levels.size() - offset});
        }

        const auto shallower = [](const Branch& a, const Branch& b){ return a.length < b.length; };
        if(!std::is_sorted(branches.begin(), branches.end(), shallower)){
            std::sort(branches.begin(), branches.end(), shallower);
        }
        accumulated.assign(1, mass[centroid]);
        for(const auto [offset, length]: branches){
            const std::span<const T> branch(levels.data() + offset, length);
            // 異なる枝の組を一度ずつ数える。各枝の添字 0 は距離 1 に対応する。
            if(std::min(accumulated.size(), length) <= convolution_internal::direct_convolution_threshold){
                for(std::size_t i = 0; i < accumulated.size(); ++i){
                    for(std::size_t j = 0; j < length; ++j){
                        answer[i + j + 1] += accumulated[i] * branch[j];
                    }
                }
            }else{
                const auto product = convolve(accumulated, branch);
                for(std::size_t i = 0; i < product.size(); ++i) answer[i + 1] += product[i];
            }
            accumulated.resize(length + 1);
            for(std::size_t i = 0; i < length; ++i) accumulated[i + 1] += branch[i];
        }
    }
    return answer;
}

} // namespace tree_distance_histogram_detail

// Sum mass[u]*mass[v] over unordered distinct vertex pairs at each distance.
template<int MOD>
std::vector<Modint<MOD>> tree_distance_pair_sums(
    const std::vector<Modint<MOD>>& mass, const std::vector<std::pair<int, int>>& edges
){
    using Mint = Modint<MOD>;
    return tree_distance_histogram_detail::pair_sums(mass, edges,
        [](const std::vector<Mint>& left, std::span<const Mint> right){
            const std::vector<Mint> input(right.begin(), right.end());
            if constexpr(convolution_internal::native_ntt_modulus<MOD>){
                return fast_convolution_ntt(left, input);
            }else return convolution_ntt(left, input);
        });
}

inline std::vector<long long> tree_distance_histogram(int n, const std::vector<std::pair<int, int>>& edges){
    if(n < 0) throw std::invalid_argument("negative distance histogram size");
    if(static_cast<std::size_t>(n) <= convolution_mod_2_64_max_input_size){
        using U64 = std::uint64_t;
        const auto counts = tree_distance_histogram_detail::pair_sums(
            std::vector<U64>(n, 1), edges,
            [](const std::vector<U64>& left, std::span<const U64> right){
                return convolution_mod_2_64(left, std::vector<U64>(right.begin(), right.end()));
            });
        return {counts.begin(), counts.end()};
    }

    constexpr long long p = 998244353, q = 469762049;
    const auto a = tree_distance_pair_sums<p>(std::vector<Modint<p>>(n, 1), edges);
    const auto b = tree_distance_pair_sums<q>(std::vector<Modint<q>>(n, 1), edges);
    const auto inverse = Modint<q>{p}.inv();
    std::vector<long long> answer(n);
    for(int i = 0; i < n; ++i){
        answer[i] = a[i].val() + p * ((b[i] - Modint<q>{a[i].val()}) * inverse).val();
    }
    return answer;
}

#endif  // CPPLIB_SRC_ALGORITHM_TREE_DYNAMIC_PROGRAMMING_TREE_DISTANCE_HISTOGRAM_HPP_INCLUDED
