#ifndef CPPLIB_SRC_ALGORITHM_MATCHING_FLOW_MINIMUM_COST_B_FLOW_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATCHING_FLOW_MINIMUM_COST_B_FLOW_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <limits>
#include <optional>
#include <stdexcept>
#include <vector>

#include "dinic.hpp"

struct MinimumCostBFlowEdge{
    int from;
    int to;
    long long lower;
    long long upper;
    long long cost;
};

struct MinimumCostBFlowResult{
    __int128 cost;
    std::vector<long long> flow;
};

struct MinimumCostBFlow{
    using Wide = __int128;

    struct ResidualEdge{
        int from;
        int to;
        long long capacity;
        Wide scaled_cost;
        int original_edge;
        int direction;
    };

    int vertex_count;
    std::vector<MinimumCostBFlowEdge> edges;
    std::vector<long long> balance;

private:
    void check_edge(int from, int to, long long lower, long long upper, const char* error) const{
        if(from < 0 || vertex_count <= from
            || to < 0 || vertex_count <= to
            || upper < lower
            || static_cast<Wide>(upper) - lower > std::numeric_limits<long long>::max())[[unlikely]]{
            throw std::runtime_error(error);
        }
    }

public:
    explicit MinimumCostBFlow(int vertex_count_)
        : vertex_count(vertex_count_ < 0
            ? throw std::runtime_error(
                "library assertion fault: range violation "
                "(MinimumCostBFlow)."
            )
            : vertex_count_),
          balance(static_cast<std::size_t>(vertex_count), 0){}

    int add_edge(
        int from,
        int to,
        long long lower,
        long long upper,
        long long cost
    ){
        check_edge(from, to, lower, upper,
            "library assertion fault: invalid edge (MinimumCostBFlow::add_edge).");
        edges.push_back({from, to, lower, upper, cost});
        return static_cast<int>(edges.size()) - 1;
    }

    void set_balance(int vertex, long long inflow_minus_outflow){
        if(vertex < 0 || vertex_count <= vertex)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: range violation "
                "(MinimumCostBFlow::set_balance)."
            );
        }
        balance[static_cast<std::size_t>(vertex)] = inflow_minus_outflow;
    }

    void add_balance(int vertex, long long inflow_minus_outflow){
        if(vertex < 0 || vertex_count <= vertex)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: range violation "
                "(MinimumCostBFlow::add_balance)."
            );
        }
        const Wide value =
            static_cast<Wide>(balance[static_cast<std::size_t>(vertex)])
            + inflow_minus_outflow;
        if(value < std::numeric_limits<long long>::min()
            || value > std::numeric_limits<long long>::max())[[unlikely]]{
            throw std::overflow_error(
                "balance overflows long long "
                "(MinimumCostBFlow::add_balance)"
            );
        }
        balance[static_cast<std::size_t>(vertex)] =
            static_cast<long long>(value);
    }

    std::vector<Wide> dual_potentials(const std::vector<long long>& flow) const{
        if(flow.size() != edges.size())
            throw std::invalid_argument("MinimumCostBFlow::dual_potentials: wrong flow size");
        for(std::size_t index = 0; index < edges.size(); ++index){
            if(flow[index] < edges[index].lower || flow[index] > edges[index].upper)
                throw std::invalid_argument("MinimumCostBFlow::dual_potentials: invalid flow");
        }
        std::vector<Wide> potential(static_cast<std::size_t>(vertex_count));
        for(int round = 0; round < vertex_count; ++round){
            bool changed = false;
            for(std::size_t index = 0; index < edges.size(); ++index){
                const auto& edge = edges[index];
                if(flow[index] < edge.upper && potential[edge.to] > potential[edge.from]+edge.cost){
                    potential[edge.to] = potential[edge.from]+edge.cost;
                    changed = true;
                }
                if(flow[index] > edge.lower && potential[edge.from] > potential[edge.to]-edge.cost){
                    potential[edge.from] = potential[edge.to]-edge.cost;
                    changed = true;
                }
            }
            if(!changed) return potential;
        }
        if(vertex_count != 0)
            throw std::domain_error("MinimumCostBFlow::dual_potentials: negative residual cycle");
        return potential;
    }

    std::optional<MinimumCostBFlowResult> solve() const{
        Wide balance_sum = 0;
        for(long long value: balance) balance_sum += value;
        if(balance_sum != 0) return std::nullopt;
        if(vertex_count > std::numeric_limits<int>::max() - 2)[[unlikely]]{
            throw std::overflow_error(
                "graph is too large (MinimumCostBFlow::solve)"
            );
        }
        const int super_source = vertex_count;
        const int super_sink = vertex_count + 1;
        MinimumCostBFlowResult result;
        result.flow.resize(edges.size());
        std::vector<Wide> remaining(balance.begin(), balance.end());
        std::vector<std::size_t> variable_edges;
        variable_edges.reserve(edges.size());
        Wide maximum_cost = 0;
        for(std::size_t index = 0; index < edges.size(); ++index){
            const auto& edge = edges[index];
            check_edge(edge.from, edge.to, edge.lower, edge.upper,
                "library assertion fault: invalid edge (MinimumCostBFlow::solve).");
            result.flow[index] = edge.lower;
            // 自己ループの流量は他の辺の実行可能性に影響しない。
            if(edge.from == edge.to){
                if(edge.cost < 0) result.flow[index] = edge.upper;
                continue;
            }
            remaining[edge.from] += edge.lower;
            remaining[edge.to] -= edge.lower;
            if(edge.lower == edge.upper) continue;
            variable_edges.push_back(index);
            const Wide cost = edge.cost;
            maximum_cost = std::max(maximum_cost, cost < 0 ? -cost : cost);
        }
        Wide required_wide = 0;
        for(Wide delta: remaining){
            if(delta > 0){
                if(delta > std::numeric_limits<long long>::max())
                    [[unlikely]]{
                    throw std::overflow_error(
                        "demand overflows long long "
                        "(MinimumCostBFlow::solve)"
                    );
                }
                required_wide += delta;
            }else if(delta < 0){
                if(-delta > std::numeric_limits<long long>::max())
                    [[unlikely]]{
                    throw std::overflow_error(
                        "supply overflows long long "
                        "(MinimumCostBFlow::solve)"
                    );
                }
            }
        }
        if(required_wide > std::numeric_limits<long long>::max())
            [[unlikely]]{
            throw std::overflow_error(
                "total demand overflows long long "
                "(MinimumCostBFlow::solve)"
            );
        }
        const long long required = static_cast<long long>(required_wide);
        if(required != 0){
            Dinic<long long> feasibility(vertex_count + 2);
            feasibility.edges.reserve(variable_edges.size() * 2);
            for(std::size_t index: variable_edges){
                const auto& edge = edges[index];
                feasibility.add_edge(edge.from, edge.to, edge.upper - edge.lower);
            }
            for(int vertex = 0; vertex < vertex_count; ++vertex){
                const auto delta = static_cast<long long>(remaining[vertex]);
                if(delta > 0) feasibility.add_edge(vertex, super_sink, delta);
                if(delta < 0) feasibility.add_edge(super_source, vertex, -delta);
            }
            if(feasibility.max_flow(super_source, super_sink, required) != required){
                return std::nullopt;
            }
            for(std::size_t local = 0; local < variable_edges.size(); ++local){
                result.flow[variable_edges[local]] += feasibility.edges[local * 2].flow;
            }
        }
        if(maximum_cost != 0) minimize_cost(result.flow, variable_edges, maximum_cost);
        result.cost = 0;
        for(std::size_t index = 0; index < edges.size(); ++index){
            result.cost += static_cast<Wide>(result.flow[index]) * edges[index].cost;
        }
        return result;
    }

private:
    void minimize_cost(
        std::vector<long long>& flow,
        const std::vector<std::size_t>& variable_edges,
        Wide maximum_cost
    ) const{
        struct Arc{
            Wide scaled_cost;
            long long capacity;
            int from;
            int to;
        };
        const Wide scale = static_cast<Wide>(vertex_count) + 1;
        std::vector<Arc> residual_edges;
        residual_edges.reserve(variable_edges.size() * 2);
        std::vector<std::vector<int>> graph(
            static_cast<std::size_t>(vertex_count)
        );
        for(std::size_t original: variable_edges){
            const auto& edge = edges[original];
            const int id = static_cast<int>(residual_edges.size());
            const Wide cost = static_cast<Wide>(edge.cost) * scale;
            graph[static_cast<std::size_t>(edge.from)].push_back(id);
            residual_edges.push_back({cost, edge.upper - flow[original], edge.from, edge.to});
            graph[static_cast<std::size_t>(edge.to)].push_back(id ^ 1);
            residual_edges.push_back({-cost, flow[original] - edge.lower, edge.to, edge.from});
        }
        auto push = [&](int edge_id, long long amount){
            auto& edge = residual_edges[static_cast<std::size_t>(edge_id)];
            auto& reverse =
                residual_edges[static_cast<std::size_t>(edge_id ^ 1)];
            edge.capacity -= amount;
            reverse.capacity += amount;
        };

        const Wide maximum_scaled_cost = maximum_cost * scale;
        Wide epsilon = 1;
        while(epsilon < maximum_scaled_cost) epsilon <<= 2;
        std::vector<Wide> potential(
            static_cast<std::size_t>(vertex_count), 0
        );
        std::vector<Wide> excess(
            static_cast<std::size_t>(vertex_count), 0
        );
        std::vector<std::size_t> pointer(
            static_cast<std::size_t>(vertex_count), 0
        );
        std::vector<int> active(static_cast<std::size_t>(vertex_count) + 1);
        const auto advance = [&](std::size_t index){
            return ++index == active.size() ? std::size_t(0) : index;
        };
        auto reduced_cost = [&](const Arc& edge){
            return edge.scaled_cost
                + potential[static_cast<std::size_t>(edge.from)]
                - potential[static_cast<std::size_t>(edge.to)];
        };

        while(true){
            // 放電の後は超過流量がすべて 0 に戻る。
            for(int edge_id = 0;
                edge_id < static_cast<int>(residual_edges.size());
                ++edge_id){
                auto& edge =
                    residual_edges[static_cast<std::size_t>(edge_id)];
                if(edge.capacity <= 0 || reduced_cost(edge) >= 0) continue;
                const long long amount = edge.capacity;
                excess[static_cast<std::size_t>(edge.from)] -= amount;
                excess[static_cast<std::size_t>(edge.to)] += amount;
                push(edge_id, amount);
            }
            std::fill(pointer.begin(), pointer.end(), 0);
            std::size_t head = 0, tail = 0;
            const auto enqueue = [&](int vertex){
                active[tail] = vertex;
                tail = advance(tail);
            };
            for(int vertex = 0; vertex < vertex_count; ++vertex){
                if(excess[static_cast<std::size_t>(vertex)] > 0){
                    enqueue(vertex);
                }
            }
            while(head != tail){
                const int vertex = active[head];
                head = advance(head);
                const auto& adjacent = graph[static_cast<std::size_t>(vertex)];
                auto& edge_pointer = pointer[static_cast<std::size_t>(vertex)];
                auto& price = potential[static_cast<std::size_t>(vertex)];
                // Residual self-loops were excluded, so only a destination's excess needs a write here.
                Wide remaining = excess[static_cast<std::size_t>(vertex)];
                while(remaining > 0){
                    while(edge_pointer < adjacent.size()){
                        const int edge_id = adjacent[edge_pointer];
                        const auto& edge =
                            residual_edges[static_cast<std::size_t>(edge_id)];
                        if(edge.capacity > 0 && edge.scaled_cost + price
                            - potential[static_cast<std::size_t>(edge.to)] < 0){
                            break;
                        }
                        ++edge_pointer;
                    }
                    if(edge_pointer == adjacent.size()){
                        bool found = false;
                        Wide minimum_reduced_cost = 0;
                        for(int edge_id: adjacent){
                            const auto& edge = residual_edges[
                                static_cast<std::size_t>(edge_id)
                            ];
                            if(edge.capacity <= 0) continue;
                            const Wide value = edge.scaled_cost + price
                                - potential[static_cast<std::size_t>(edge.to)];
                            if(!found || value < minimum_reduced_cost){
                                found = true;
                                minimum_reduced_cost = value;
                            }
                        }
                        if(!found)[[unlikely]]{
                            throw std::logic_error(
                                "active vertex has no residual edge "
                                "(MinimumCostBFlow::solve)"
                            );
                        }
                        price -= minimum_reduced_cost + epsilon;
                        edge_pointer = 0;
                        continue;
                    }
                    const int edge_id = adjacent[edge_pointer];
                    auto& edge =
                        residual_edges[static_cast<std::size_t>(edge_id)];
                    const long long amount = static_cast<long long>(std::min(
                        remaining,
                        static_cast<Wide>(edge.capacity)
                    ));
                    const int to = edge.to;
                    auto& destination_excess = excess[static_cast<std::size_t>(to)];
                    const bool was_nonpositive = destination_excess <= 0;
                    remaining -= amount;
                    destination_excess += amount;
                    push(edge_id, amount);
                    // キュー待ちの頂点の超過流量は正のままなので二重に追加されない。
                    if(was_nonpositive && destination_excess > 0) enqueue(to);
                }
                excess[static_cast<std::size_t>(vertex)] = 0;
            }
            if(epsilon == 1) break;
            epsilon >>= 2;
        }

        for(std::size_t local = 0; local < variable_edges.size(); ++local){
            const auto index = variable_edges[local];
            flow[index] = edges[index].upper - residual_edges[2 * local].capacity;
        }
    }
};

#endif  // CPPLIB_SRC_ALGORITHM_MATCHING_FLOW_MINIMUM_COST_B_FLOW_HPP_INCLUDED
