#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_SPECIALIZED_ROUTE_OPTIMIZATION_MINIMUM_MEAN_CYCLE_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_SPECIALIZED_ROUTE_OPTIMIZATION_MINIMUM_MEAN_CYCLE_HPP_INCLUDED

#include <algorithm>
#include <limits>
#include <numeric>
#include <optional>
#include <stdexcept>
#include <vector>

#include "../../connectivity/strongly_connected/strongly_connected_components.hpp"

struct MinimumMeanCycleEdge{
    int from;
    int to;
    long long weight;
};

struct MinimumMeanCycleResult{
    long long numerator;
    int denominator;
    long double mean;
};

inline std::optional<MinimumMeanCycleResult> minimum_mean_cycle(
    int vertex_count,
    const std::vector<MinimumMeanCycleEdge>& edges
){
    if(vertex_count < 0)[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: range violation (minimum_mean_cycle)."
        );
    }
    for(const auto& edge: edges){
        if(edge.from < 0 || vertex_count <= edge.from
            || edge.to < 0 || vertex_count <= edge.to)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: range violation "
                "(minimum_mean_cycle)."
            );
        }
    }
    if(edges.empty()) return std::nullopt;
    std::vector<std::vector<int>> graph(static_cast<std::size_t>(vertex_count));
    for(const auto& edge: edges) graph[edge.from].push_back(edge.to);
    const auto scc = strongly_connected_components_detail::find_components<false>(graph);
    std::vector<int> size(static_cast<std::size_t>(scc.count), 0);
    std::vector<int> local(static_cast<std::size_t>(vertex_count));
    for(int v = 0; v < vertex_count; ++v) local[v] = size[scc.id[v]]++;

    using Wide = __int128;
    bool found = false;
    Wide best_numerator = 0;
    int best_denominator = 1;
    const auto consider = [&](Wide numerator, int denominator){
        if(!found || numerator * best_denominator < best_numerator * denominator){
            found = true;
            best_numerator = numerator;
            best_denominator = denominator;
        }
    };
    // A cycle cannot cross components. Singleton components need no DP.
    std::vector<std::vector<MinimumMeanCycleEdge>> internal(size.size());
    for(const auto& edge: edges){
        const int id = scc.id[edge.from];
        if(id != scc.id[edge.to]) continue;
        if(size[id] == 1) consider(edge.weight, 1);
        else internal[id].push_back({local[edge.from], local[edge.to], edge.weight});
    }

    constexpr Wide infinity = Wide{1} << 120;
    for(int id = 0; id < scc.count; ++id){
        const int n = size[id];
        if(n == 1) continue;
        // Start at any vertex with cost zero. Every vertex has an incoming
        // internal edge, so all distances are finite at every length.
        std::vector<std::vector<Wide>> distance(
            static_cast<std::size_t>(n) + 1,
            std::vector<Wide>(static_cast<std::size_t>(n), infinity)
        );
        std::fill(distance[0].begin(), distance[0].end(), Wide{0});
        for(int length = 1; length <= n; ++length){
            const auto& previous = distance[length - 1];
            auto& current = distance[length];
            for(const auto& edge: internal[id]){
                current[edge.to] = std::min(
                    current[edge.to], previous[edge.from] + static_cast<Wide>(edge.weight)
                );
            }
        }

        for(int vertex = 0; vertex < n; ++vertex){
            const Wide last = distance[n][vertex];
            Wide maximum_numerator = last;
            int maximum_denominator = n;
            for(int length = 1; length < n; ++length){
                const Wide numerator = last - distance[length][vertex];
                const int denominator = n - length;
                if(maximum_numerator * denominator < numerator * maximum_denominator){
                    maximum_numerator = numerator;
                    maximum_denominator = denominator;
                }
            }
            consider(maximum_numerator, maximum_denominator);
        }
    }
    if(!found) return std::nullopt;
    Wide absolute = best_numerator < 0 ? -best_numerator : best_numerator;
    long long remainder = static_cast<long long>(
        absolute % static_cast<Wide>(best_denominator)
    );
    int divisor = std::gcd(best_denominator, static_cast<int>(remainder));
    best_numerator /= divisor;
    best_denominator /= divisor;
    if(best_numerator < std::numeric_limits<long long>::min()
        || best_numerator > std::numeric_limits<long long>::max())[[unlikely]]{
        throw std::overflow_error(
            "minimum_mean_cycle numerator overflows long long"
        );
    }
    long long numerator = static_cast<long long>(best_numerator);
    return MinimumMeanCycleResult{
        numerator,
        best_denominator,
        static_cast<long double>(numerator)
            / static_cast<long double>(best_denominator)
    };
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_SPECIALIZED_ROUTE_OPTIMIZATION_MINIMUM_MEAN_CYCLE_HPP_INCLUDED
