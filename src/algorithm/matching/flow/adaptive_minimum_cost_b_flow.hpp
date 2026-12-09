#ifndef CPPLIB_SRC_ALGORITHM_MATCHING_FLOW_ADAPTIVE_MINIMUM_COST_B_FLOW_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATCHING_FLOW_ADAPTIVE_MINIMUM_COST_B_FLOW_HPP_INCLUDED

#include "adaptive_core_cost_scaling.hpp"
#include "minimum_cost_b_flow.hpp"

// Same input/output convention as MinimumCostBFlow. Existing solvers are unchanged.
struct AdaptiveMinimumCostBFlow : MinimumCostBFlow {
    using MinimumCostBFlow::MinimumCostBFlow;

    std::optional<MinimumCostBFlowResult> solve() const {
        using Core = adaptive_cost_scaling_detail::Core;
        if (vertex_count < 0 || balance.size() != static_cast<std::size_t>(vertex_count))
            throw std::invalid_argument("AdaptiveMinimumCostBFlow: invalid vertex count or balance");
        const std::size_t limit = std::numeric_limits<int>::max() / 2;
        if (edges.size() > limit || static_cast<std::size_t>(vertex_count) > limit - edges.size())
            throw std::length_error("AdaptiveMinimumCostBFlow: too many edges or vertices");
        Wide sum = 0;
        for (long long b : balance) sum += b;
        if (sum != 0) return std::nullopt;
        MinimumCostBFlowResult result{0, std::vector<long long>(edges.size())};
        std::vector<Wide> remaining(balance.begin(), balance.end());
        for (std::size_t i = 0; i < edges.size(); ++i) {
            const auto& e = edges[i];
            if (e.from < 0 || e.from >= vertex_count || e.to < 0 || e.to >= vertex_count ||
                e.upper < e.lower || Wide(e.upper) - e.lower > std::numeric_limits<long long>::max())
                throw std::invalid_argument("AdaptiveMinimumCostBFlow: invalid edge");
            result.flow[i] = e.from == e.to && e.cost < 0 ? e.upper : e.lower;
            if (e.from != e.to) {
                remaining[e.from] += e.lower;
                remaining[e.to] -= e.lower;
            }
        }
        if (std::any_of(remaining.begin(), remaining.end(), [](Wide b) { return b != 0; })) {
            // Reuse the existing feasibility implementation, but skip its cost optimization.
            MinimumCostBFlow feasibility = *this;
            for (auto& e : feasibility.edges) e.cost = 0;
            auto feasible = feasibility.solve();
            if (!feasible) return std::nullopt;
            result.flow = std::move(feasible->flow);
        }
        bool optimize = false;
        for (std::size_t i = 0; i < edges.size(); ++i) {
            const auto& e = edges[i];
            if (e.from == e.to) result.flow[i] = e.cost < 0 ? e.upper : e.lower;
            else if ((e.cost < 0 && result.flow[i] < e.upper) ||
                     (e.cost > 0 && result.flow[i] > e.lower)) optimize = true;
        }
        if (optimize) {
            Core core(vertex_count);
            std::vector<int> ids(edges.size(), -1);
            core.arcs.reserve(edges.size() * 2);
            for (std::size_t i = 0; i < edges.size(); ++i) {
                const auto& e = edges[i];
                if (e.from != e.to && e.lower < e.upper)
                    ids[i] = core.add_edge(e.from, e.to, e.upper - result.flow[i],
                                           result.flow[i] - e.lower, e.cost);
            }
            core.solve();
            for (std::size_t i = 0; i < edges.size(); ++i)
                if (ids[i] >= 0) result.flow[i] = edges[i].upper - core.arcs[ids[i]].cap;
        }
        for (std::size_t i = 0; i < edges.size(); ++i) {
            Wide term = Wide(result.flow[i]) * edges[i].cost;
            if (__builtin_add_overflow(result.cost, term, &result.cost))
                throw std::overflow_error("AdaptiveMinimumCostBFlow: total cost overflow");
        }
        return result;
    }
};

#endif  // CPPLIB_SRC_ALGORITHM_MATCHING_FLOW_ADAPTIVE_MINIMUM_COST_B_FLOW_HPP_INCLUDED
