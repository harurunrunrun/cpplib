#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_SPANNING_TREE_MANHATTAN_MST_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_SPANNING_TREE_MANHATTAN_MST_HPP_INCLUDED

#include <algorithm>
#include <bit>
#include <cstdint>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

template<class T>
struct ManhattanMstPoint{
    T x;
    T y;
};

template<class T>
struct ManhattanMstEdge{
    int from;
    int to;
    T cost;
};

template<class T>
struct ManhattanMstResult{
    T cost;
    std::vector<ManhattanMstEdge<T>> edges;
};

namespace manhattan_mst_internal{

class SweepSet{
    int size;
    std::vector<std::vector<std::uint64_t>> levels;

public:
    explicit SweepSet(int size_): size(size_){
        std::size_t count = size;
        do{
            count = (count + 63) / 64;
            levels.emplace_back(count);
        }while(count > 1);
    }

    void set(std::size_t position, bool present){
        for(auto& words: levels){
            const std::size_t index = position / 64;
            auto& word = words[index];
            const bool empty = word == 0;
            const auto bit = std::uint64_t(1) << (position % 64);
            if(present) word |= bit;
            else word &= ~bit;
            if(empty == (word == 0)) break;
            position = index;
        }
    }

    int next(std::size_t position) const{
        for(std::size_t level = 0; level < levels.size(); ++level){
            const std::size_t index = position / 64;
            if(index >= levels[level].size()) break;
            const auto suffix = levels[level][index] & (~std::uint64_t(0) << (position % 64));
            if(suffix != 0){
                position = index * 64 + std::countr_zero(suffix);
                while(level > 0){
                    --level;
                    position = position * 64 + std::countr_zero(levels[level][position]);
                }
                return static_cast<int>(position);
            }
            position = index + 1;
        }
        return size;
    }
};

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

} // namespace manhattan_mst_internal

template<class T>
ManhattanMstResult<T> manhattan_mst(std::vector<ManhattanMstPoint<T>> points){
    if(points.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))[[unlikely]]{
        throw std::length_error("manhattan_mst vertex count exceeds int range");
    }
    const int n = static_cast<int>(points.size());
    ManhattanMstResult<T> result{T(0), {}};
    if(n <= 1) return result;
    constexpr bool widen = std::is_integral_v<T> && std::is_signed_v<T> && sizeof(T) <= sizeof(long long);
    using Wide = std::conditional_t<widen, __int128, T>;

    std::vector<ManhattanMstEdge<T>> candidates;
    candidates.reserve(static_cast<std::size_t>(n) * 4);
    {
        std::vector<int> order(static_cast<std::size_t>(n));
        std::iota(order.begin(), order.end(), 0);
        std::vector<int> x_rank(n), y_rank(n);
        const auto compress = [&](auto coordinate, std::vector<int>& rank){
            std::sort(order.begin(), order.end(), [&](int left, int right){
                return points[left].*coordinate < points[right].*coordinate;
            });
            int groups = 1;
            rank[order[0]] = 0;
            for(int i = 1; i < n; ++i){
                if(points[order[i - 1]].*coordinate != points[order[i]].*coordinate) ++groups;
                rank[order[i]] = groups - 1;
            }
            return groups;
        };
        const int x_count = compress(&ManhattanMstPoint<T>::x, x_rank);
        const int y_count = compress(&ManhattanMstPoint<T>::y, y_rank);

        std::vector<Wide> sum(n);
        const auto magnitude = [](Wide value){ return value < Wide(0) ? -value : value; };

        for(int flip = 0; flip < 2; flip++){
            for(int i = 0; i < n; ++i){
                const Wide x = points[i].x;
                sum[i] = (flip ? -x : x) + Wide(points[i].y);
            }
            std::sort(order.begin(), order.end(), [&](int left, int right){
                if(sum[left] != sum[right]) return sum[left] < sum[right];
                return left < right;
            });
            for(int swp = 0; swp < 2; swp++){
                const int count = swp ? x_count : y_count;
                manhattan_mst_internal::SweepSet sweep(count);
                std::vector<int> occupant(count);
                for(int i: order){
                    const int rank = swp ? (flip ? x_rank[i] : x_count - 1 - x_rank[i])
                        : y_count - 1 - y_rank[i];
                    for(int key = sweep.next(rank); key < count; key = sweep.next(key)){
                        const int j = occupant[key];
                        const Wide a = points[i].x, b = points[j].x;
                        const Wide dx = flip ? -a - (-b) : a - b;
                        const Wide dy = Wide(points[i].y) - Wide(points[j].y);
                        if(swp ? dy < dx : dx < dy) break;
                        const Wide cost = magnitude(dx) + magnitude(dy);
                        if constexpr(widen){
                            // Such an edge cannot occur in a tree with a representable total.
                            if(cost <= std::numeric_limits<T>::max()) candidates.push_back({i, j, static_cast<T>(cost)});
                        }else{
                            candidates.push_back({i, j, cost});
                        }
                        sweep.set(key, false);
                    }
                    occupant[rank] = i;
                    sweep.set(rank, true);
                }
            }
        }
    }
    std::vector<ManhattanMstPoint<T>>().swap(points);

    std::stable_sort(candidates.begin(), candidates.end(), [](const auto& a, const auto& b){
        return a.cost < b.cost;
    });
    manhattan_mst_internal::Dsu dsu(n);
    result.edges.reserve(static_cast<std::size_t>(n - 1));
    Wide total(0);
    for(const auto& e: candidates){
        if(dsu.merge(e.from, e.to)){
            total += e.cost;
            result.edges.push_back(e);
            if(result.edges.size() == static_cast<std::size_t>(n - 1)) break;
        }
    }
    if constexpr(widen){
        if(result.edges.size() != static_cast<std::size_t>(n - 1)
            || total > std::numeric_limits<T>::max())[[unlikely]]{
            throw std::overflow_error("Manhattan minimum spanning tree cost exceeds the result type");
        }
    }
    result.cost = static_cast<T>(total);
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_SPANNING_TREE_MANHATTAN_MST_HPP_INCLUDED
