#ifndef CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_RESOURCE_MINIMUM_COST_PATH_WITH_RESOURCE_LIMIT_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_RESOURCE_MINIMUM_COST_PATH_WITH_RESOURCE_LIMIT_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <limits>
#include <optional>
#include <stdexcept>
#include <vector>

struct ResourceConstrainedEdge {
    int to;
    int resource_usage;
    long long cost;
};

struct ResourceConstrainedPathResult {
    long long cost;
    int resource_used;
};

inline std::optional<ResourceConstrainedPathResult>
minimum_cost_path_with_resource_limit(
    const std::vector<std::vector<ResourceConstrainedEdge>>& graph,
    int source,
    int target,
    int resource_limit
){
    if(graph.empty() ||
       graph.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()) ||
       source < 0 ||
       target < 0 ||
       source >= static_cast<int>(graph.size()) ||
       target >= static_cast<int>(graph.size()) ||
       resource_limit < 0)[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: invalid graph, endpoint, or resource limit "
            "(minimum_cost_path_with_resource_limit)."
        );
    }

    int max_usage = 0;
    for(const auto& edges: graph){
        for(const auto& edge: edges){
            if(edge.to < 0 ||
               edge.to >= static_cast<int>(graph.size()) ||
               edge.resource_usage <= 0 ||
               edge.cost < 0)[[unlikely]]{
                throw std::runtime_error(
                    "library assertion fault: invalid resource-constrained edge "
                    "(minimum_cost_path_with_resource_limit)."
                );
            }
            if(edge.resource_usage <= resource_limit){
                max_usage = std::max(max_usage, edge.resource_usage);
            }
        }
    }
    if(source == target) return ResourceConstrainedPathResult{0, 0};
    if(max_usage == 0) return std::nullopt;

    using Wide = __int128_t;
    const Wide infinity = Wide(1) << 126;
    // A transition advances by 1..max_usage, so it never writes the current row.
    const std::size_t rows = static_cast<std::size_t>(max_usage) + 1;
    std::vector<std::vector<Wide>> pending(rows, std::vector<Wide>(graph.size(), infinity));
    std::vector<Wide> best(graph.size(), infinity);
    pending[0][source] = 0;
    int best_resource = -1;
    std::size_t last = 0;
    std::size_t row = 0;
    for(std::size_t used = 0; used <= last; ++used){
        auto& current = pending[row];
        if(current[target] < best[target]){
            best[target] = current[target];
            best_resource = static_cast<int>(used);
            if(best[target] == 0) break;
        }
        for(std::size_t vertex = 0; vertex < graph.size(); ++vertex){
            const Wide cost = current[vertex];
            if(cost == infinity) continue;
            current[vertex] = infinity;
            // A cheaper or equal prefix using less resource dominates this one.
            // Nonnegative edge costs also rule out improving an existing answer.
            if(cost >= best[vertex] || cost >= best[target]) continue;
            best[vertex] = cost;
            for(const auto& edge: graph[vertex]){
                if(edge.resource_usage > resource_limit - static_cast<int>(used)) continue;
                const Wide candidate = cost + static_cast<Wide>(edge.cost);
                if(candidate >= best[edge.to]) continue;
                const auto step = static_cast<std::size_t>(edge.resource_usage);
                const auto next = row + step;
                Wide& destination = pending[next < rows ? next : next - rows][edge.to];
                if(candidate < destination){
                    destination = candidate;
                    last = std::max(last, used + step);
                }
            }
        }
        if(++row == rows) row = 0;
    }
    const Wide best_cost = best[target];
    if(best_resource < 0) return std::nullopt;
    if(best_cost > std::numeric_limits<long long>::max())[[unlikely]]{
        throw std::overflow_error(
            "library assertion fault: result overflow "
            "(minimum_cost_path_with_resource_limit)."
        );
    }
    return ResourceConstrainedPathResult{
        static_cast<long long>(best_cost),
        best_resource
    };
}

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_RESOURCE_MINIMUM_COST_PATH_WITH_RESOURCE_LIMIT_HPP_INCLUDED
