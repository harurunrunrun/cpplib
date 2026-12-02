#ifndef CPPLIB_SRC_ALGORITHM_MATCHING_FLOW_MIN_COST_FLOW_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATCHING_FLOW_MIN_COST_FLOW_HPP_INCLUDED

#include <algorithm>
#include <functional>
#include <limits>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

template<class T>
struct MinCostFlowEdge{
    int from;
    int to;
    T cap;
    T flow;
    T cost;
};

template<class T>
struct MinCostFlowResult{
    T flow;
    T cost;
};

template<class T>
struct MinCostFlow{
private:
    static constexpr bool exact_integer = std::is_integral_v<T> && std::is_signed_v<T>
        && sizeof(T) <= sizeof(long long);
    using Cost = std::conditional_t<exact_integer, __int128, T>;

public:
    struct InternalEdge{
        int to;
        int rev;
        T cap;
        T cost;
        int id;
    };

    int n;
    std::vector<MinCostFlowEdge<T>> edges;
    std::vector<std::vector<InternalEdge>> graph;

    explicit MinCostFlow(int n_)
        : n(n_ < 0
            ? throw std::runtime_error(
                "library assertion fault: range violation (MinCostFlow)."
            )
            : n_),
          graph(static_cast<std::size_t>(n)){}

    int add_edge(int from, int to, T cap, T cost){
        if(from < 0 || n <= from || to < 0 || n <= to || cap < T(0))[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (MinCostFlow::add_edge).");
        }
        int id = static_cast<int>(edges.size());
        edges.push_back({from, to, cap, T(0), cost});
        int from_rev = static_cast<int>(graph[static_cast<std::size_t>(to)].size());
        int to_rev = static_cast<int>(graph[static_cast<std::size_t>(from)].size());
        if(from == to) from_rev++;
        graph[static_cast<std::size_t>(from)].push_back({to, from_rev, cap, cost, id});
        const T reverse_cost = static_cast<T>(-static_cast<Cost>(cost));
        graph[static_cast<std::size_t>(to)].push_back({from, to_rev, T(0), reverse_cost, id});
        return id;
    }

private:
    Cost residual_cost(int from, const InternalEdge& edge) const{
        if constexpr(exact_integer){
            // The negation of the smallest T is represented only in the wider type.
            if(edge.cost == std::numeric_limits<T>::min() && edges[edge.id].from != from)[[unlikely]]{
                return -static_cast<Cost>(edge.cost);
            }
        }
        return edge.cost;
    }

    std::vector<Cost> initial_potentials(int source) const{
        std::vector<Cost> distance(static_cast<std::size_t>(n), Cost(0));
        if constexpr(exact_integer){
            const bool has_negative = std::any_of(edges.begin(), edges.end(), [](const auto& edge){
                return (edge.cost < 0 && edge.flow < edge.cap) || (edge.cost > 0 && edge.flow > 0);
            });
            if(!has_negative) return distance;
        }
        std::vector<int> scheduled_at(static_cast<std::size_t>(n));
        std::vector<int> active, next;
        scheduled_at[static_cast<std::size_t>(source)] = -1;
        const auto relax = [&](int vertex, int pass, auto&& schedule){
            for(const InternalEdge& edge: graph[static_cast<std::size_t>(vertex)]){
                if(edge.cap <= T(0)) continue;
                const auto to = static_cast<std::size_t>(edge.to);
                const Cost candidate = distance[static_cast<std::size_t>(vertex)] + residual_cost(vertex, edge);
                if(scheduled_at[to] != 0 && !(candidate < distance[to])) continue;
                if(pass == n)[[unlikely]]{
                    throw std::runtime_error(
                        "library assertion fault: reachable negative cycle "
                        "(MinCostFlow::min_cost_flow)."
                    );
                }
                distance[to] = candidate;
                if(scheduled_at[to] == 0) scheduled_at[to] = -1;
                schedule(edge.to);
            }
        };
        const auto enqueue = [&](int vertex, int pass){
            if(scheduled_at[static_cast<std::size_t>(vertex)] != pass){
                scheduled_at[static_cast<std::size_t>(vertex)] = pass;
                next.push_back(vertex);
            }
        };

        // A first sweep can propagate through edges already in vertex order.
        const bool forward = source < n / 2;
        const int step = forward ? 1 : -1;
        const int end = forward ? n : -1;
        for(int vertex = source; vertex != end; vertex += step){
            if(scheduled_at[static_cast<std::size_t>(vertex)] == 0) continue;
            relax(vertex, 1, [&](int to){
                if(forward ? to <= vertex : to >= vertex) enqueue(to, 1);
            });
        }
        active.swap(next);
        // Subsequent passes scan only vertices with improved distances.
        for(int pass = 2; !active.empty(); ++pass){
            for(int vertex: active){
                relax(vertex, pass, [&](int to){ enqueue(to, pass); });
            }
            if(next.empty()) break;
            active.swap(next);
            next.clear();
        }
        return distance;
    }

public:
    MinCostFlowResult<T> min_cost_flow(
        int source,
        int sink,
        T flow_limit = std::numeric_limits<T>::max() / 4,
        T inf = std::numeric_limits<T>::max() / 4
    ){
        if(source < 0 || n <= source || sink < 0 || n <= sink || source == sink || flow_limit < T(0))[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (MinCostFlow::min_cost_flow).");
        }
        MinCostFlowResult<T> result{T(0), T(0)};
        if(flow_limit == T(0)) return result;
        std::vector<Cost> potential = initial_potentials(source);
        std::vector<Cost> distance(static_cast<std::size_t>(n), Cost(inf));
        std::vector<char> reached(static_cast<std::size_t>(n));
        std::vector<int> parent_vertex(static_cast<std::size_t>(n));
        std::vector<int> parent_edge(static_cast<std::size_t>(n));
        using QueueEntry = std::pair<Cost, int>;
        std::vector<QueueEntry> queue;
        std::vector<int> touched, settled;
        const std::greater<QueueEntry> farther;
        const auto enqueue = [&](const Cost& cost, int vertex){
            if constexpr(exact_integer){
                if(vertex == sink) vertex = -1;
            }
            queue.emplace_back(cost, vertex);
            std::push_heap(queue.begin(), queue.end(), farther);
        };
        while(result.flow < flow_limit){
            for(int vertex: touched) reached[vertex] = 0;
            touched.clear();
            settled.clear();
            queue.clear();
            distance[static_cast<std::size_t>(source)] = Cost(0);
            reached[static_cast<std::size_t>(source)] = 1;
            touched.push_back(source);
            enqueue(Cost(0), source);
            while(!queue.empty()){
                std::pop_heap(queue.begin(), queue.end(), farther);
                auto [current_distance, vertex] = std::move(queue.back());
                queue.pop_back();
                if constexpr(exact_integer){
                    if(vertex == -1) vertex = sink;
                }
                if(distance[static_cast<std::size_t>(vertex)]
                    < current_distance){
                    continue;
                }
                if constexpr(exact_integer){
                    if(vertex == sink) break;
                    settled.push_back(vertex);
                }
                const auto& adjacent = graph[static_cast<std::size_t>(vertex)];
                for(int edge_index = 0;
                    edge_index < static_cast<int>(adjacent.size());
                    ++edge_index){
                    const InternalEdge& edge =
                        adjacent[static_cast<std::size_t>(edge_index)];
                    if(edge.cap <= T(0)) continue;
                    const Cost reduced_cost = residual_cost(vertex, edge)
                        + potential[static_cast<std::size_t>(vertex)]
                        - potential[static_cast<std::size_t>(edge.to)];
                    const Cost candidate = current_distance + reduced_cost;
                    if constexpr(exact_integer){
                        if(reached[sink] && !(candidate < distance[sink])) continue;
                    }
                    if(reached[static_cast<std::size_t>(edge.to)]
                        && !(candidate < distance[static_cast<std::size_t>(edge.to)])){
                        continue;
                    }
                    distance[static_cast<std::size_t>(edge.to)] = candidate;
                    if(!reached[edge.to]) touched.push_back(edge.to);
                    reached[static_cast<std::size_t>(edge.to)] = 1;
                    parent_vertex[static_cast<std::size_t>(edge.to)] = vertex;
                    parent_edge[static_cast<std::size_t>(edge.to)] = edge_index;
                    enqueue(candidate, edge.to);
                }
            }
            if(!reached[static_cast<std::size_t>(sink)]) break;
            if constexpr(exact_integer){
                // Capped distance updates, shifted uniformly by the sink distance.
                for(int vertex: settled) potential[vertex] += distance[vertex] - distance[sink];
            }else{
                for(int vertex: touched){
                    potential[static_cast<std::size_t>(vertex)] +=
                        distance[static_cast<std::size_t>(vertex)];
                }
            }

            T add = flow_limit - result.flow;
            for(int vertex = sink; vertex != source;
                vertex = parent_vertex[static_cast<std::size_t>(vertex)]){
                const int previous =
                    parent_vertex[static_cast<std::size_t>(vertex)];
                const int edge_index =
                    parent_edge[static_cast<std::size_t>(vertex)];
                add = std::min(add, graph[static_cast<std::size_t>(previous)]
                    [static_cast<std::size_t>(edge_index)].cap);
            }
            const Cost path_cost = potential[sink] - potential[source];
            if constexpr(exact_integer){
                const Cost high = static_cast<Cost>(std::numeric_limits<T>::max()) - result.cost;
                const Cost low = static_cast<Cost>(std::numeric_limits<T>::min()) - result.cost;
                if((path_cost > 0 && path_cost > high / add)
                    || (path_cost < 0 && path_cost < low / add))[[unlikely]]{
                    throw std::overflow_error("minimum flow cost exceeds the result type");
                }
                result.cost = static_cast<T>(result.cost + add * path_cost);
            }else{
                result.cost += add * path_cost;
            }
            for(int vertex = sink; vertex != source;
                vertex = parent_vertex[static_cast<std::size_t>(vertex)]){
                const int previous =
                    parent_vertex[static_cast<std::size_t>(vertex)];
                const int edge_index =
                    parent_edge[static_cast<std::size_t>(vertex)];
                auto& e = graph[static_cast<std::size_t>(previous)]
                    [static_cast<std::size_t>(edge_index)];
                e.cap -= add;
                graph[static_cast<std::size_t>(e.to)][static_cast<std::size_t>(e.rev)].cap += add;
                if(edges[static_cast<std::size_t>(e.id)].from == previous){
                    edges[static_cast<std::size_t>(e.id)].flow += add;
                }else{
                    edges[static_cast<std::size_t>(e.id)].flow -= add;
                }
            }
            result.flow += add;
        }
        return result;
    }

    std::optional<T> min_cost_for_exact_flow(
        int source,
        int sink,
        T required_flow,
        T inf = std::numeric_limits<T>::max() / 4
    ){
        const auto result = min_cost_flow(source, sink, required_flow, inf);
        if(result.flow != required_flow) return std::nullopt;
        return result.cost;
    }
};

#endif  // CPPLIB_SRC_ALGORITHM_MATCHING_FLOW_MIN_COST_FLOW_HPP_INCLUDED
