#ifndef CPPLIB_SRC_STRUCTURE_GRAPH_DYNAMIC_CONNECTIVITY_OFFLINE_DYNAMIC_COMPONENT_AGGREGATE_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_GRAPH_DYNAMIC_CONNECTIVITY_OFFLINE_DYNAMIC_COMPONENT_AGGREGATE_HPP_INCLUDED

#include <algorithm>
#include <bit>
#include <cstddef>
#include <limits>
#include <map>
#include <numeric>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

#include "../../array/static_or_vector.hpp"

template<auto Monoid>
struct DynamicComponentQuery{
    using S = typename std::remove_cvref_t<decltype(Monoid)>::S;
    int type, first, second = -1;
    S value = Monoid.e();
};

template<auto Monoid>
std::vector<typename DynamicComponentQuery<Monoid>::S> offline_dynamic_component_aggregate(
    const std::vector<typename DynamicComponentQuery<Monoid>::S>& initial,
    const std::vector<DynamicComponentQuery<Monoid>>& queries
){
    using S = typename DynamicComponentQuery<Monoid>::S;
    if(queries.empty()) return {};
    const int n = cpplib_detail::checked_int_size(initial.size());
    cpplib_detail::checked_int_size(queries.size());

    const auto request_count = static_cast<int>(std::count_if(queries.begin(), queries.end(),
        [](const auto& query){ return query.type == 3; }));
    struct Interval{
        int begin, end, first, second;
        S value;
    };
    std::vector<Interval> intervals;
    std::vector<int> requests;
    requests.reserve(request_count);
    {
        struct ActiveEdge{
            int begin = 0;
            int multiplicity = 0;
        };
        std::map<std::pair<int, int>, ActiveEdge> active;
        // Only component requests need leaves in the time tree.
        int time = 0;
        const auto close_edge = [&](const auto& edge, int begin, int end){
            if(begin < end && edge.first != edge.second){
                intervals.push_back({begin, end, edge.first, edge.second, Monoid.e()});
            }
        };
        for(const auto& query: queries){
            if(query.type < 0 || query.type > 3 || query.first < 0 || query.first >= n){
                throw std::invalid_argument("offline_dynamic_component_aggregate: invalid query");
            }
            if(query.type <= 1){
                if(query.second < 0 || query.second >= n){
                    throw std::out_of_range("offline_dynamic_component_aggregate: invalid endpoint");
                }
                const auto [first, second] = std::minmax(query.first, query.second);
                const auto edge = std::pair{first, second};
                if(query.type == 0){
                    auto& state = active[edge];
                    if(state.multiplicity++ == 0) state.begin = time;
                }else{
                    const auto iterator = active.find(edge);
                    if(iterator == active.end() || iterator->second.multiplicity == 0){
                        throw std::invalid_argument("offline_dynamic_component_aggregate: absent edge removal");
                    }
                    auto& state = iterator->second;
                    if(--state.multiplicity == 0) close_edge(edge, state.begin, time);
                }
            }else if(query.type == 2){
                if(time < request_count){
                    intervals.push_back({time, request_count, query.first, -1, query.value});
                }
            }else{
                requests.push_back(query.first);
                ++time;
            }
        }
        for(const auto& [edge, state]: active){
            if(state.multiplicity > 0) close_edge(edge, state.begin, request_count);
        }
    }

    std::vector<S> answer;
    answer.reserve(requests.size());
    if(intervals.empty()){
        for(int vertex: requests) answer.push_back(initial[vertex]);
        return answer;
    }

    const std::size_t base = std::bit_ceil(requests.size());
    if(base > std::numeric_limits<std::size_t>::max() / 2){
        throw std::length_error("offline dynamic component time tree is too large");
    }
    const auto cover = [&](const Interval& interval, auto visit){
        std::size_t left = base + interval.begin, right = base + interval.end;
        for(; left < right; left /= 2, right /= 2){
            if(left & 1U) visit(left++);
            if(right & 1U) visit(--right);
        }
    };

    std::vector<std::size_t> offset(2 * base + 1);
    for(const Interval& interval: intervals){
        cover(interval, [&](std::size_t node){ ++offset[node]; });
    }
    std::partial_sum(offset.begin(), offset.end(), offset.begin());
    std::vector<int> event_ids(offset.back());
    // Write backwards from each node's end to retain its event order.
    for(std::size_t id = intervals.size(); id-- > 0;){
        cover(intervals[id], [&](std::size_t node){ event_ids[--offset[node]] = static_cast<int>(id); });
    }

    std::vector<int> parent(n, -1);
    std::vector<S> aggregate = initial;
    const auto leader = [&](int vertex){
        while(parent[vertex] >= 0) vertex = parent[vertex];
        return vertex;
    };
    struct Change{
        int first, second, parent_first, parent_second;
        S value;
    };
    std::vector<Change> history;
    const auto dfs = [&](auto&& self, std::size_t node) -> void{
        const std::size_t snapshot = history.size();
        for(std::size_t i = offset[node]; i < offset[node + 1]; ++i){
            const auto& event = intervals[event_ids[i]];
            int first = leader(event.first);
            if(event.second == -1){
                history.push_back({first, -1, 0, 0, aggregate[first]});
                aggregate[first] = Monoid.op(aggregate[first], event.value);
            }else{
                int second = leader(event.second);
                if(first == second) continue;
                if(parent[first] > parent[second]) std::swap(first, second);
                history.push_back({first, second, parent[first], parent[second], aggregate[first]});
                parent[first] += parent[second];
                parent[second] = first;
                aggregate[first] = Monoid.op(aggregate[first], aggregate[second]);
            }
        }
        if(node >= base){
            const std::size_t time = node - base;
            if(time < requests.size()) answer.push_back(aggregate[leader(requests[time])]);
        }else{
            self(self, node * 2);
            self(self, node * 2 + 1);
        }
        while(history.size() > snapshot){
            const auto& change = history.back();
            aggregate[change.first] = change.value;
            if(change.second >= 0){
                parent[change.first] = change.parent_first;
                parent[change.second] = change.parent_second;
            }
            history.pop_back();
        }
    };
    dfs(dfs, 1);
    return answer;
}

#endif  // CPPLIB_SRC_STRUCTURE_GRAPH_DYNAMIC_CONNECTIVITY_OFFLINE_DYNAMIC_COMPONENT_AGGREGATE_HPP_INCLUDED
