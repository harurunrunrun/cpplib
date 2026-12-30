#ifndef CPPLIB_SRC_APPROXIMATE_CLUSTERING_FACILITY_LOCATION_HPP_INCLUDED
#define CPPLIB_SRC_APPROXIMATE_CLUSTERING_FACILITY_LOCATION_HPP_INCLUDED

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

#include "common.hpp"

namespace approximate::clustering {

struct FacilityLocationResult {
    std::vector<std::size_t> facilities;
    // labels[c] is a position in facilities.
    std::vector<std::size_t> labels;
    long double cost = 0.0L;
    std::size_t local_search_iterations = 0;
};

namespace detail {

inline FacilityLocationResult evaluate_facilities(
    const std::vector<std::vector<long double>>& distance,
    const std::vector<long double>& opening_cost,
    std::vector<std::size_t> facilities
){
    std::sort(facilities.begin(), facilities.end());
    FacilityLocationResult result;
    result.facilities = std::move(facilities);
    for(const std::size_t facility: result.facilities){
        result.cost = checked_cost_sum(
            result.cost, opening_cost[facility], "facility-location cost overflowed"
        );
    }
    if(distance.empty() || distance.front().empty()) return result;
    result.labels.resize(distance.front().size());
    for(std::size_t client = 0; client < distance.front().size(); ++client){
        std::size_t best_position = 0;
        long double best_distance = distance[result.facilities[0]][client];
        for(std::size_t position = 1; position < result.facilities.size(); ++position){
            const long double candidate = distance[result.facilities[position]][client];
            if(candidate < best_distance ||
               (candidate == best_distance &&
                result.facilities[position] < result.facilities[best_position])){
                best_position = position;
                best_distance = candidate;
            }
        }
        result.labels[client] = best_position;
        result.cost = checked_cost_sum(
            result.cost, best_distance, "facility-location cost overflowed"
        );
    }
    return result;
}

template<class Distance>
std::vector<std::vector<long double>> facility_distance_matrix(
    std::size_t facility_count,
    std::size_t client_count,
    Distance& distance
){
    std::vector<std::vector<long double>> matrix(
        facility_count, std::vector<long double>(client_count)
    );
    for(std::size_t facility = 0; facility < facility_count; ++facility){
        for(std::size_t client = 0; client < client_count; ++client){
            matrix[facility][client] = checked_distance(static_cast<long double>(
                std::invoke(distance, facility, client)
            ));
        }
    }
    return matrix;
}

inline void validate_opening_costs(const std::vector<long double>& opening_cost){
    if(opening_cost.empty()){
        throw std::invalid_argument("at least one candidate facility is required");
    }
    for(const long double cost: opening_cost){
        if(!std::isfinite(cost) || cost < 0.0L){
            throw std::invalid_argument(
                "facility opening costs must be finite and nonnegative"
            );
        }
    }
}

template<class Distance>
FacilityLocationResult facility_location_search(
    std::size_t facility_count,
    std::size_t client_count,
    const std::vector<long double>& opening_cost,
    Distance& distance,
    std::size_t maximum_iterations
){
    if(opening_cost.size() != facility_count){
        throw std::invalid_argument("one opening cost is required per facility");
    }
    validate_opening_costs(opening_cost);
    const auto matrix = facility_distance_matrix(facility_count, client_count, distance);
    if(client_count == 0) return {};

    const long double infinity = std::numeric_limits<long double>::infinity();
    std::vector<long double> nearest(client_count, infinity);
    std::vector<long double> second(client_count, infinity);
    const auto add_distances = [&](std::size_t facility){
        for(std::size_t client = 0; client < client_count; ++client){
            const long double value = matrix[facility][client];
            if(value < nearest[client]){
                second[client] = nearest[client];
                nearest[client] = value;
            }else if(value < second[client]){
                // Keep duplicates: removing one tied facility leaves another.
                second[client] = value;
            }
        }
    };

    std::vector<std::size_t> current, trial, best;
    long double current_cost = infinity;
    std::size_t iterations = 0;
    while(true){
        best.clear();
        long double best_cost = current_cost;
        std::size_t added = facility_count;
        const auto consider = [&](std::size_t facility, auto connection){
            // Preserve the original accumulation order and check every candidate,
            // including those that cannot improve the incumbent.
            long double cost = 0.0L;
            for(const std::size_t id: trial){
                cost = checked_cost_sum(
                    cost, opening_cost[id], "facility-location cost overflowed"
                );
            }
            for(std::size_t client = 0; client < client_count; ++client){
                cost = checked_cost_sum(
                    cost, connection(client), "facility-location cost overflowed"
                );
            }
            if(cost < best_cost ||
               (cost == best_cost && cost < current_cost && trial < best)){
                best_cost = cost;
                best = trial;
                added = facility;
            }
        };

        // The first pass over an empty solution ranks the singleton facilities.
        for(std::size_t facility = 0; facility < facility_count; ++facility){
            const auto it = std::lower_bound(current.begin(), current.end(), facility);
            if(it != current.end() && *it == facility) continue;
            trial = current;
            trial.insert(trial.begin() + (it - current.begin()), facility);
            consider(facility, [&](std::size_t client){
                return std::min(nearest[client], matrix[facility][client]);
            });
        }

        // When greedy additions stop, the first local step only needs drops.
        const bool local = iterations != 0 || best.empty();
        if(local && iterations < maximum_iterations && current.size() > 1){
            for(std::size_t pos = 0; pos < current.size(); ++pos){
                trial = current;
                trial.erase(trial.begin() + static_cast<std::ptrdiff_t>(pos));
                consider(facility_count, [&](std::size_t client){
                    return matrix[current[pos]][client] == nearest[client]
                        ? second[client] : nearest[client];
                });
            }
        }
        if(best.empty()) break;
        current.swap(best);
        current_cost = best_cost;
        if(local && ++iterations == maximum_iterations) break;
        if(added != facility_count){
            add_distances(added);
        }else{
            // A drop can change both nearest neighbors. Rebuild only once,
            // after choosing the winning move.
            std::fill(nearest.begin(), nearest.end(), infinity);
            std::fill(second.begin(), second.end(), infinity);
            for(const std::size_t facility: current) add_distances(facility);
        }
    }
    // Rounding can leave every singleton cost infinite.
    if(current.empty()) return {{}, {}, current_cost, iterations};
    auto result = evaluate_facilities(matrix, opening_cost, std::move(current));
    result.local_search_iterations = iterations;
    return result;
}

}  // namespace detail

template<class Distance>
[[nodiscard]] FacilityLocationResult greedy_facility_location(
    std::size_t facility_count,
    std::size_t client_count,
    const std::vector<long double>& opening_cost,
    Distance distance
){
    return detail::facility_location_search(
        facility_count, client_count, opening_cost, distance, 0
    );
}

template<class Distance>
[[nodiscard]] FacilityLocationResult facility_add_drop_local_search(
    std::size_t facility_count,
    std::size_t client_count,
    const std::vector<long double>& opening_cost,
    Distance distance,
    std::size_t maximum_iterations = 100
){
    return detail::facility_location_search(
        facility_count, client_count, opening_cost, distance, maximum_iterations
    );
}

}  // namespace approximate::clustering

#endif  // CPPLIB_SRC_APPROXIMATE_CLUSTERING_FACILITY_LOCATION_HPP_INCLUDED
