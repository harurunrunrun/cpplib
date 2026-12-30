#ifndef CPPLIB_SRC_APPROXIMATE_ROUTING_INSERTION_HEURISTICS_HPP_INCLUDED
#define CPPLIB_SRC_APPROXIMATE_ROUTING_INSERTION_HEURISTICS_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

#include "distance_matrix.hpp"
#include "tour_cost.hpp"

namespace approximate::routing {

namespace internal {

template<class DistanceMatrix>
auto insertion_delta(
    const DistanceMatrix& distance,
    const std::vector<int>& tour,
    int vertex,
    std::size_t position
) -> distance_cost_t<DistanceMatrix> {
    const std::size_t current = static_cast<std::size_t>(tour[position]);
    const std::size_t previous = static_cast<std::size_t>(
        tour[position == 0 ? tour.size() - 1 : position - 1]
    );
    const std::size_t inserted = static_cast<std::size_t>(vertex);
    return distance[previous][inserted] + distance[inserted][current]
        - distance[previous][current];
}

template<class DistanceMatrix>
std::pair<std::size_t, distance_cost_t<DistanceMatrix>>
cheapest_position(
    const DistanceMatrix& distance,
    const std::vector<int>& tour,
    int vertex
){
    std::size_t best_position = 0;
    auto best_delta = insertion_delta(distance, tour, vertex, 0);
    for(std::size_t position = 1; position < tour.size(); ++position){
        const auto delta = insertion_delta(distance, tour, vertex, position);
        if(delta < best_delta){
            best_delta = delta;
            best_position = position;
        }
    }
    return {best_position, best_delta};
}

// Each insertion splits just one edge. Keep the cheapest few positions for
// each unused vertex, ordered by (delta, position) to preserve ties.
template<class Cost, std::size_t MaxChoices>
struct InsertionChoices {
    using Choice = std::pair<Cost, std::size_t>;
    std::array<Choice, MaxChoices> best{};
    std::size_t count = 0;

    template<class DistanceMatrix>
    void update(
        const DistanceMatrix& distance, const std::vector<int>& tour,
        int vertex, std::size_t split, std::size_t limit
    ){
        std::size_t first_new = split;
        for(std::size_t i = 0; i < count; ++i){
            auto& position = best[i].second;
            if(position == split){
                const Cost delta = insertion_delta(distance, tour, vertex, split);
                if(delta < best[i].first || best[i].first < delta){
                    // A cached choice changed rank. Rebuild from all edges.
                    count = 0;
                    break;
                }
                // An equal-cost replacement keeps the same position and rank.
                best[i].first = delta;
                first_new = split + 1;
            }
            if(position > split) ++position;
        }
        const std::size_t begin = count == 0 ? 0 : first_new;
        const std::size_t end = count == 0 ? tour.size() : split + 2;
        for(std::size_t pos = begin; pos < end; ++pos){
            Choice candidate{insertion_delta(distance, tour, vertex, pos), pos};
            if(count == limit && !(candidate < best[count - 1])) continue;
            if(count < limit) ++count;
            std::size_t i = count - 1;
            while(i > 0 && candidate < best[i - 1]){
                best[i] = best[i - 1];
                --i;
            }
            best[i] = candidate;
        }
    }
};

template<class DistanceMatrix>
std::vector<int> singleton_seed(
    const DistanceMatrix& distance,
    std::size_t start
){
    const std::size_t n = validate_distance_matrix(distance);
    if(n == 0){
        if(start != 0) throw std::out_of_range("start is outside an empty matrix");
        return {};
    }
    if(start >= n) throw std::out_of_range("start vertex is outside the matrix");
    return {static_cast<int>(start)};
}

}  // namespace internal

template<class DistanceMatrix>
std::vector<int> nearest_neighbor_tour(
    const DistanceMatrix& distance,
    std::size_t start = 0
){
    const std::size_t n = internal::validate_distance_matrix(distance);
    if(n == 0){
        if(start != 0) throw std::out_of_range("start is outside an empty matrix");
        return {};
    }
    if(start >= n) throw std::out_of_range("start vertex is outside the matrix");

    std::vector<int> tour;
    tour.reserve(n);
    std::vector<unsigned char> used(n, 0);
    std::size_t current = start;
    used[current] = 1;
    tour.push_back(static_cast<int>(current));
    while(tour.size() < n){
        std::size_t next = n;
        for(std::size_t vertex = 0; vertex < n; ++vertex){
            if(used[vertex] != 0) continue;
            if(next == n || distance[current][vertex] < distance[current][next]){
                next = vertex;
            }
        }
        used[next] = 1;
        tour.push_back(static_cast<int>(next));
        current = next;
    }
    return tour;
}

template<class DistanceMatrix>
std::vector<int> repeated_nearest_neighbor_tour(
    const DistanceMatrix& distance
){
    const std::size_t n = internal::validate_distance_matrix(distance);
    if(n == 0) return {};
    std::vector<int> best = nearest_neighbor_tour(distance, 0);
    auto best_cost = tour_cost(distance, best);
    for(std::size_t start = 1; start < n; ++start){
        std::vector<int> candidate = nearest_neighbor_tour(distance, start);
        const auto candidate_cost = tour_cost(distance, candidate);
        if(candidate_cost < best_cost){
            best = std::move(candidate);
            best_cost = candidate_cost;
        }
    }
    return best;
}

template<class DistanceMatrix>
std::vector<int> nearest_insertion_tour(
    const DistanceMatrix& distance,
    std::size_t start = 0
){
    const std::size_t n = internal::validate_distance_matrix(distance);
    std::vector<int> tour = internal::singleton_seed(distance, start);
    if(n < 2) return tour;
    std::vector<unsigned char> used(n, 0);
    std::vector<internal::distance_cost_t<DistanceMatrix>> nearest(n);
    used[start] = 1;
    for(std::size_t vertex = 0; vertex < n; ++vertex){
        nearest[vertex] = distance[start][vertex];
    }

    while(tour.size() < n){
        std::size_t selected = n;
        for(std::size_t vertex = 0; vertex < n; ++vertex){
            if(used[vertex] != 0) continue;
            if(selected == n || nearest[vertex] < nearest[selected]) selected = vertex;
        }
        const auto [position, ignored_delta] = internal::cheapest_position(
            distance,
            tour,
            static_cast<int>(selected)
        );
        static_cast<void>(ignored_delta);
        using Difference = std::vector<int>::difference_type;
        tour.insert(
            tour.begin() + static_cast<Difference>(position),
            static_cast<int>(selected)
        );
        used[selected] = 1;
        for(std::size_t vertex = 0; vertex < n; ++vertex){
            if(
                used[vertex] == 0
                && distance[selected][vertex] < nearest[vertex]
            ) nearest[vertex] = distance[selected][vertex];
        }
    }
    return tour;
}

template<class DistanceMatrix>
std::vector<int> cheapest_insertion_tour(
    const DistanceMatrix& distance,
    std::size_t start = 0
){
    const std::size_t n = internal::validate_distance_matrix(distance);
    std::vector<int> tour = internal::singleton_seed(distance, start);
    if(n < 2) return tour;
    std::vector<unsigned char> used(n, 0);
    used[start] = 1;
    using Cost = internal::distance_cost_t<DistanceMatrix>;
    std::vector<internal::InsertionChoices<Cost, 1>> cache(n);
    std::size_t split = 0;

    while(tour.size() < n){
        std::size_t selected = n;
        std::size_t selected_position = 0;
        Cost selected_delta{};
        for(std::size_t vertex = 0; vertex < n; ++vertex){
            if(used[vertex] != 0) continue;
            cache[vertex].update(distance, tour, static_cast<int>(vertex), split, 1);
            const auto& [delta, position] = cache[vertex].best[0];
            if(selected == n || delta < selected_delta){
                selected = vertex;
                selected_position = position;
                selected_delta = delta;
            }
        }
        using Difference = std::vector<int>::difference_type;
        tour.insert(
            tour.begin() + static_cast<Difference>(selected_position),
            static_cast<int>(selected)
        );
        used[selected] = 1;
        split = selected_position;
    }
    return tour;
}

template<class DistanceMatrix>
std::vector<int> farthest_insertion_tour(
    const DistanceMatrix& distance,
    std::size_t start = 0
){
    const std::size_t n = internal::validate_distance_matrix(distance);
    std::vector<int> tour = internal::singleton_seed(distance, start);
    if(n < 2) return tour;
    std::vector<unsigned char> used(n, 0);
    std::vector<internal::distance_cost_t<DistanceMatrix>> nearest(n);
    used[start] = 1;
    for(std::size_t vertex = 0; vertex < n; ++vertex){
        nearest[vertex] = distance[start][vertex];
    }

    while(tour.size() < n){
        std::size_t selected = n;
        for(std::size_t vertex = 0; vertex < n; ++vertex){
            if(used[vertex] != 0) continue;
            if(selected == n || nearest[selected] < nearest[vertex]) selected = vertex;
        }
        const auto [position, ignored_delta] = internal::cheapest_position(
            distance,
            tour,
            static_cast<int>(selected)
        );
        static_cast<void>(ignored_delta);
        using Difference = std::vector<int>::difference_type;
        tour.insert(
            tour.begin() + static_cast<Difference>(position),
            static_cast<int>(selected)
        );
        used[selected] = 1;
        for(std::size_t vertex = 0; vertex < n; ++vertex){
            if(
                used[vertex] == 0
                && distance[selected][vertex] < nearest[vertex]
            ) nearest[vertex] = distance[selected][vertex];
        }
    }
    return tour;
}

template<class DistanceMatrix>
std::vector<int> arbitrary_insertion_tour(
    const DistanceMatrix& distance,
    const std::vector<int>& insertion_order
){
    const std::size_t n = internal::validate_distance_matrix(distance);
    if(insertion_order.size() != n){
        throw std::invalid_argument(
            "insertion_order must contain every vertex exactly once"
        );
    }
    internal::validate_tour_vertices(insertion_order, n);
    std::vector<unsigned char> used(n, 0);
    for(const int vertex : insertion_order){
        const std::size_t index = static_cast<std::size_t>(vertex);
        if(used[index] != 0){
            throw std::invalid_argument(
                "insertion_order must contain every vertex exactly once"
            );
        }
        used[index] = 1;
    }
    if(n == 0) return {};

    std::vector<int> tour{insertion_order.front()};
    tour.reserve(n);
    for(std::size_t index = 1; index < n; ++index){
        const int vertex = insertion_order[index];
        const auto [position, ignored_delta] = internal::cheapest_position(
            distance,
            tour,
            vertex
        );
        static_cast<void>(ignored_delta);
        using Difference = std::vector<int>::difference_type;
        tour.insert(
            tour.begin() + static_cast<Difference>(position),
            vertex
        );
    }
    return tour;
}

template<class DistanceMatrix>
std::vector<int> arbitrary_insertion_tour(const DistanceMatrix& distance){
    const std::size_t n = internal::validate_distance_matrix(distance);
    std::vector<int> insertion_order(n);
    for(std::size_t vertex = 0; vertex < n; ++vertex){
        insertion_order[vertex] = static_cast<int>(vertex);
    }
    return arbitrary_insertion_tour(distance, insertion_order);
}

template<class DistanceMatrix>
std::vector<int> regret_insertion_tour(
    const DistanceMatrix& distance,
    std::size_t start = 0,
    std::size_t regret_k = 2
){
    const std::size_t n = internal::validate_distance_matrix(distance);
    if(regret_k == 0) throw std::invalid_argument("regret_k must be positive");
    std::vector<int> tour = internal::singleton_seed(distance, start);
    if(n < 2) return tour;
    std::vector<unsigned char> used(n, 0);
    used[start] = 1;
    using Cost = internal::distance_cost_t<DistanceMatrix>;
    using Choice = std::pair<Cost, std::size_t>;
    std::vector<internal::InsertionChoices<Cost, 3>> cache(regret_k <= 3 ? n : 0);
    std::vector<Choice> choices;
    if(regret_k > 3) choices.reserve(n);
    std::size_t split = 0;

    while(tour.size() < n){
        std::size_t selected = n;
        std::size_t selected_position = 0;
        Cost selected_regret{};
        Cost selected_best{};
        const std::size_t kth = std::min(regret_k, tour.size()) - 1;
        for(std::size_t vertex = 0; vertex < n; ++vertex){
            if(used[vertex] != 0) continue;
            const int candidate = static_cast<int>(vertex);
            const Choice* ranked;
            if(regret_k <= 3){
                cache[vertex].update(distance, tour, candidate, split, regret_k);
                ranked = cache[vertex].best.data();
            }else{
                choices.clear();
                for(std::size_t pos = 0; pos < tour.size(); ++pos){
                    choices.emplace_back(
                        internal::insertion_delta(distance, tour, candidate, pos), pos
                    );
                }
                // Only positions 0 and kth are needed. The prefix need not be sorted.
                auto pivot = choices.begin() + kth;
                std::nth_element(choices.begin(), pivot, choices.end());
                if(kth != 0){
                    std::iter_swap(choices.begin(), std::min_element(choices.begin(), pivot));
                }
                ranked = choices.data();
            }
            const auto regret = ranked[kth].first - ranked[0].first;
            if(
                selected == n || selected_regret < regret
                || (!(regret < selected_regret) && ranked[0].first < selected_best)
            ){
                selected = vertex;
                selected_position = ranked[0].second;
                selected_regret = regret;
                selected_best = ranked[0].first;
            }
        }
        using Difference = std::vector<int>::difference_type;
        tour.insert(
            tour.begin() + static_cast<Difference>(selected_position),
            static_cast<int>(selected)
        );
        used[selected] = 1;
        split = selected_position;
    }
    return tour;
}

}  // namespace approximate::routing

#endif  // CPPLIB_SRC_APPROXIMATE_ROUTING_INSERTION_HEURISTICS_HPP_INCLUDED
