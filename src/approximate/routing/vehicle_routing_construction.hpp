#ifndef CPPLIB_SRC_APPROXIMATE_ROUTING_VEHICLE_ROUTING_CONSTRUCTION_HPP_INCLUDED
#define CPPLIB_SRC_APPROXIMATE_ROUTING_VEHICLE_ROUTING_CONSTRUCTION_HPP_INCLUDED

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

#include "distance_matrix.hpp"

namespace approximate::routing {

struct RoutingTimeWindow {
    long double earliest = 0;
    long double latest = std::numeric_limits<long double>::infinity();
    long double service_time = 0;
};

namespace construction_detail {

template<class DistanceMatrix>
long double insertion_distance_delta(
    const DistanceMatrix& distance,
    const std::vector<int>& route,
    std::size_t depot,
    std::size_t vertex,
    std::size_t position
) {
    const std::size_t previous = position == 0
        ? depot : static_cast<std::size_t>(route[position - 1]);
    const std::size_t next = position == route.size()
        ? depot : static_cast<std::size_t>(route[position]);
    return static_cast<long double>(distance[previous][vertex])
         + static_cast<long double>(distance[vertex][next])
         - static_cast<long double>(distance[previous][next]);
}

struct RouteTiming {
    long double time;
    long double waiting;

    bool visit(long double travel, const RoutingTimeWindow& window) {
        time += travel;
        if(time < window.earliest){
            waiting += window.earliest - time;
            time = window.earliest;
        }
        if(time > window.latest) return false;
        time += window.service_time;
        return true;
    }
};

inline constexpr long double infeasible_time = std::numeric_limits<long double>::infinity();

// Do not cache reads of a user-defined matrix or conversions of custom costs.
template<class Matrix>
inline constexpr bool cache_route_times = false;

template<class Cost>
inline constexpr bool cache_route_times<std::vector<std::vector<Cost>>> =
    std::is_arithmetic_v<Cost>;

template<class DistanceMatrix>
bool exact_route_times(
    const DistanceMatrix& distance,
    const std::vector<RoutingTimeWindow>& windows
) {
    // At most N travel times, N service times and one earliest time
    // determine a clock. Leave headroom for differences and waiting totals.
    const long double limit =
        std::ldexp(1.0L, std::numeric_limits<long double>::digits - 4) / distance.size();
    const auto exact = [limit](long double x){
        return x >= 0 && x <= limit && std::trunc(x) == x;
    };
    for(const auto& window : windows){
        if(!exact(window.earliest) || !exact(window.service_time)
           || (window.latest != infeasible_time && !exact(window.latest))) return false;
    }
    for(const auto& row : distance){
        for(const auto value : row){
            if(!exact(static_cast<long double>(value))) return false;
        }
    }
    return true;
}

struct RouteSuffix {
    long double duration;
    long double earliest_return;
    long double latest_arrival;

    // The route before insertion is feasible, so waiting for an opening
    // never violates a later deadline if arrival is within this bound.
    RouteTiming finish(long double arrival, long double waiting) const {
        if(arrival > latest_arrival) return {infeasible_time, infeasible_time};
        const long double direct = arrival + duration;
        const long double end = std::max(direct, earliest_return);
        return {end, waiting + (end - direct)};
    }
};

template<class DistanceMatrix>
void build_route_suffixes(
    const DistanceMatrix& distance,
    const std::vector<int>& route,
    const std::vector<RoutingTimeWindow>& windows,
    std::size_t depot,
    std::vector<RouteSuffix>& suffix
) {
    suffix.resize(route.size() + 1);
    suffix.back() = {0, -infeasible_time, windows[depot].latest};
    std::size_t next = depot;
    for(std::size_t i = route.size(); i > 0; --i){
        const std::size_t v = static_cast<std::size_t>(route[i - 1]);
        const long double step = windows[v].service_time
            + static_cast<long double>(distance[v][next]);
        const long double duration = step + suffix[i].duration;
        suffix[i - 1] = {
            duration,
            std::max(windows[v].earliest + duration, suffix[i].earliest_return),
            std::min(windows[v].latest, suffix[i].latest_arrival - step)
        };
        next = v;
    }
}

template<class DistanceMatrix>
RouteTiming route_schedule(
    const DistanceMatrix& distance,
    const std::vector<int>& route,
    const std::vector<RoutingTimeWindow>& time_window,
    std::size_t depot,
    std::vector<RouteTiming>& prefix,
    const std::vector<RouteSuffix>& suffix,
    std::size_t position = std::numeric_limits<std::size_t>::max(),
    std::size_t inserted = 0
) {
    RouteTiming state{time_window[depot].earliest, 0};
    std::size_t previous = depot;
    // Without an insertion, record the state just before each position.
    // Otherwise simulate the inserted stop without constructing a new route.
    const bool inserting = position <= route.size();
    std::size_t start = 0;
    if constexpr(cache_route_times<DistanceMatrix>){
        if(inserting){
            state = prefix[position];
            start = position;
            if(position != 0) previous = static_cast<std::size_t>(route[position - 1]);
        }else{
            prefix.resize(route.size() + 1);
            prefix[0] = state;
        }
    }
    for(std::size_t i = start; i <= route.size(); ++i){
        if(i == position){
            if(!state.visit(static_cast<long double>(distance[previous][inserted]),
                            time_window[inserted])) return {infeasible_time, infeasible_time};
            previous = inserted;
        }
        const std::size_t vertex = i == route.size() ? depot : static_cast<std::size_t>(route[i]);
        const long double travel = static_cast<long double>(distance[previous][vertex]);
        if(i == position && !suffix.empty()){
            return suffix[i].finish(state.time + travel, state.waiting);
        }
        if(i == route.size()){
            state.time += travel;
            if(state.time > time_window[depot].latest) return {infeasible_time, infeasible_time};
            break;
        }
        if(!state.visit(travel, time_window[vertex])) return {infeasible_time, infeasible_time};
        if constexpr(cache_route_times<DistanceMatrix>){
            if(!inserting) prefix[i + 1] = state;
        }
        previous = vertex;
    }
    return state;
}

template<class DistanceMatrix>
void validate_vrp_input(
    const DistanceMatrix& distance,
    const std::vector<long double>& demand,
    long double capacity,
    std::size_t depot
) {
    const std::size_t n = internal::validate_distance_matrix(distance);
    if(n > static_cast<std::size_t>(std::numeric_limits<int>::max())){
        throw std::length_error("vertex count does not fit in int");
    }
    if(depot >= n && n != 0) throw std::out_of_range("depot is outside matrix");
    if(n == 0) throw std::invalid_argument("VRP needs a depot");
    if(demand.size() != n){
        throw std::invalid_argument("demand has wrong size");
    }
    if(demand[depot] != 0){
        throw std::invalid_argument("depot demand must be zero");
    }
    if(!(capacity >= 0) || !std::isfinite(capacity)){
        throw std::invalid_argument("capacity must be finite and nonnegative");
    }
    for(std::size_t vertex = 0; vertex < n; ++vertex){
        if(!(demand[vertex] >= 0) || !std::isfinite(demand[vertex])){
            throw std::invalid_argument(
                "every demand must be finite and nonnegative"
            );
        }
        if(vertex != depot && demand[vertex] > capacity){
            throw std::domain_error("a customer exceeds vehicle capacity");
        }
    }
}

enum class TimeInsertionRule { mole_jameson, solomon_i1, solomon_i2, solomon_i3 };

template<class DistanceMatrix>
std::vector<std::vector<int>> time_window_insertion_routes(
    const DistanceMatrix& distance,
    const std::vector<long double>& demand,
    long double capacity,
    const std::vector<RoutingTimeWindow>& time_window,
    std::size_t depot,
    TimeInsertionRule rule
) {
    validate_vrp_input(distance, demand, capacity, depot);
    const std::size_t n = distance.size();
    if(time_window.size() != n){
        throw std::invalid_argument("time_window has wrong size");
    }
    for(const RoutingTimeWindow& window : time_window){
        if(!std::isfinite(window.earliest)
           || !(window.latest >= window.earliest)
           || !(window.service_time >= 0)
           || !std::isfinite(window.service_time)){
            throw std::invalid_argument("invalid time window");
        }
    }
    std::vector<RouteTiming> prefix;
    std::vector<RouteSuffix> suffix;
    bool exact = false;
    if constexpr(cache_route_times<DistanceMatrix>){
        exact = exact_route_times(distance, time_window);
    }
    std::vector<unsigned char> served(n, 0);
    served[depot] = 1;
    std::size_t remaining = n - 1;
    std::vector<std::vector<int>> routes;

    while(remaining != 0){
        std::size_t seed = n;
        for(std::size_t vertex = 0; vertex < n; ++vertex){
            if(served[vertex]) continue;
            RouteTiming trip{time_window[depot].earliest, 0};
            if(!trip.visit(static_cast<long double>(distance[depot][vertex]),
                           time_window[vertex])) continue;
            trip.time += static_cast<long double>(distance[vertex][depot]);
            if(!std::isfinite(trip.time) || trip.time > time_window[depot].latest) continue;
            if(seed == n
               || time_window[vertex].latest < time_window[seed].latest
               || (time_window[vertex].latest == time_window[seed].latest
                   && distance[depot][seed] < distance[depot][vertex])){
                seed = vertex;
            }
        }
        if(seed == n){
            throw std::domain_error(
                "an unserved customer has no feasible depot round trip"
            );
        }
        std::vector<int> route{static_cast<int>(seed)};
        long double load = demand[seed];
        served[seed] = 1;
        --remaining;

        for(;;){
            const auto old_schedule = route_schedule(
                distance, route, time_window, depot, prefix, suffix
            );
            if(exact) build_route_suffixes(distance, route, time_window, depot, suffix);
            std::size_t selected = n;
            std::size_t selected_position = 0;
            long double selected_primary =
                std::numeric_limits<long double>::infinity();
            long double selected_secondary =
                std::numeric_limits<long double>::infinity();
            for(std::size_t vertex = 0; vertex < n; ++vertex){
                if(served[vertex] || load + demand[vertex] > capacity) continue;
                for(std::size_t position = 0;
                    position <= route.size(); ++position){
                    const auto schedule = route_schedule(
                        distance, route, time_window, depot, prefix, suffix, position, vertex
                    );
                    if(!std::isfinite(schedule.time)) continue;
                    const long double distance_delta =
                        insertion_distance_delta(
                            distance, route, depot, vertex, position
                        );
                    const long double time_delta =
                        schedule.time - old_schedule.time;
                    const long double waiting_delta =
                        schedule.waiting - old_schedule.waiting;
                    long double primary = 0;
                    long double secondary = 0;
                    if(rule == TimeInsertionRule::mole_jameson){
                        const long double urgency =
                            time_window[vertex].latest
                            - time_window[vertex].earliest;
                        primary = distance_delta + time_delta
                                + 0.25L * waiting_delta;
                        secondary = urgency;
                    }else{
                        long double alpha = 1;
                        long double lambda = 1;
                        if(rule == TimeInsertionRule::solomon_i2){
                            alpha = 0;
                            lambda = 1;
                        }else if(rule == TimeInsertionRule::solomon_i3){
                            alpha = 0.5L;
                            lambda = 2;
                        }
                        const long double c1 =
                            alpha * distance_delta
                            + (1 - alpha) * time_delta;
                        primary =
                            -(lambda
                              * static_cast<long double>(
                                  distance[depot][vertex]
                              )
                              - c1);
                        secondary = c1;
                    }
                    if(primary < selected_primary
                       || (primary == selected_primary
                           && (secondary < selected_secondary
                               || (secondary == selected_secondary
                                   && (vertex < selected
                                       || (vertex == selected
                                           && position
                                               < selected_position)))))){
                        selected = vertex;
                        selected_position = position;
                        selected_primary = primary;
                        selected_secondary = secondary;
                    }
                }
            }
            if(selected == n) break;
            route.insert(
                route.begin()
                    + static_cast<std::vector<int>::difference_type>(
                        selected_position
                    ),
                static_cast<int>(selected)
            );
            load += demand[selected];
            served[selected] = 1;
            --remaining;
        }
        routes.push_back(std::move(route));
    }
    return routes;
}

}  // namespace construction_detail

template<class DistanceMatrix>
std::vector<std::vector<int>> fisher_jaikumar_routes(
    const DistanceMatrix& distance,
    const std::vector<long double>& demand,
    long double vehicle_capacity,
    std::size_t vehicle_count,
    std::size_t depot = 0
) {
    construction_detail::validate_vrp_input(
        distance, demand, vehicle_capacity, depot
    );
    const std::size_t n = distance.size();
    if(vehicle_count == 0 && n > 1){
        throw std::invalid_argument("vehicle_count must be positive");
    }
    long double total_demand = 0;
    for(std::size_t vertex = 0; vertex < n; ++vertex){
        if(vertex != depot) total_demand += demand[vertex];
    }
    if(total_demand > vehicle_capacity * vehicle_count){
        throw std::domain_error("fleet capacity is insufficient");
    }
    std::vector<std::vector<int>> routes(vehicle_count);
    if(n == 1) return routes;

    const std::size_t seed_count = std::min(vehicle_count, n - 1);
    std::vector<std::size_t> seed;
    seed.reserve(seed_count);
    std::vector<unsigned char> selected(n, 0);
    selected[depot] = 1;
    while(seed.size() < seed_count){
        std::size_t best = n;
        long double best_separation = -1;
        for(std::size_t vertex = 0; vertex < n; ++vertex){
            if(selected[vertex]) continue;
            long double separation =
                static_cast<long double>(distance[depot][vertex]);
            for(const std::size_t existing : seed){
                separation = std::min(
                    separation,
                    static_cast<long double>(distance[existing][vertex])
                );
            }
            if(best == n || separation > best_separation
               || (separation == best_separation && vertex < best)){
                best = vertex;
                best_separation = separation;
            }
        }
        selected[best] = 1;
        seed.push_back(best);
    }

    std::vector<long double> load(vehicle_count, 0);
    std::vector<unsigned char> assigned(n, 0);
    assigned[depot] = 1;
    for(std::size_t route = 0; route < seed_count; ++route){
        routes[route].push_back(static_cast<int>(seed[route]));
        load[route] += demand[seed[route]];
        assigned[seed[route]] = 1;
    }
    std::size_t assigned_count = 1 + seed_count;
    while(assigned_count < n){
        std::size_t customer = n;
        std::size_t best_route = vehicle_count;
        long double best_regret = -1;
        long double best_cost = 0;
        for(std::size_t vertex = 0; vertex < n; ++vertex){
            if(assigned[vertex]) continue;
            long double first_cost =
                std::numeric_limits<long double>::infinity();
            long double second_cost = first_cost;
            std::size_t first_route = vehicle_count;
            for(std::size_t route = 0; route < vehicle_count; ++route){
                if(load[route] + demand[vertex] > vehicle_capacity) continue;
                const std::size_t route_seed =
                    route < seed_count ? seed[route] : depot;
                const long double allocation_cost =
                    static_cast<long double>(distance[vertex][route_seed])
                    - static_cast<long double>(distance[depot][route_seed]);
                if(allocation_cost < first_cost){
                    second_cost = first_cost;
                    first_cost = allocation_cost;
                    first_route = route;
                }else if(allocation_cost < second_cost){
                    second_cost = allocation_cost;
                }
            }
            if(first_route == vehicle_count) continue;
            const long double regret = std::isfinite(second_cost)
                ? second_cost - first_cost
                : std::numeric_limits<long double>::infinity();
            if(customer == n || regret > best_regret
               || (regret == best_regret
                   && (first_cost < best_cost
                       || (first_cost == best_cost && vertex < customer)))){
                customer = vertex;
                best_route = first_route;
                best_regret = regret;
                best_cost = first_cost;
            }
        }
        if(customer == n){
            throw std::domain_error(
                "the greedy assignment cannot satisfy vehicle capacities"
            );
        }
        auto& route = routes[best_route];
        std::size_t position = 0;
        long double delta = std::numeric_limits<long double>::infinity();
        for(std::size_t candidate = 0;
            candidate <= route.size(); ++candidate){
            const long double candidate_delta =
                construction_detail::insertion_distance_delta(
                    distance, route, depot, customer, candidate
                );
            if(candidate_delta < delta){
                delta = candidate_delta;
                position = candidate;
            }
        }
        route.insert(
            route.begin()
                + static_cast<std::vector<int>::difference_type>(position),
            static_cast<int>(customer)
        );
        load[best_route] += demand[customer];
        assigned[customer] = 1;
        ++assigned_count;
    }
    return routes;
}

template<class DistanceMatrix>
std::vector<std::vector<int>> mole_jameson_routes(
    const DistanceMatrix& distance,
    const std::vector<long double>& demand,
    long double vehicle_capacity,
    const std::vector<RoutingTimeWindow>& time_window,
    std::size_t depot = 0
) {
    return construction_detail::time_window_insertion_routes(
        distance, demand, vehicle_capacity, time_window, depot,
        construction_detail::TimeInsertionRule::mole_jameson
    );
}

template<class DistanceMatrix>
std::vector<std::vector<int>> solomon_i1_routes(
    const DistanceMatrix& distance,
    const std::vector<long double>& demand,
    long double vehicle_capacity,
    const std::vector<RoutingTimeWindow>& time_window,
    std::size_t depot = 0
) {
    return construction_detail::time_window_insertion_routes(
        distance, demand, vehicle_capacity, time_window, depot,
        construction_detail::TimeInsertionRule::solomon_i1
    );
}

template<class DistanceMatrix>
std::vector<std::vector<int>> solomon_i2_routes(
    const DistanceMatrix& distance,
    const std::vector<long double>& demand,
    long double vehicle_capacity,
    const std::vector<RoutingTimeWindow>& time_window,
    std::size_t depot = 0
) {
    return construction_detail::time_window_insertion_routes(
        distance, demand, vehicle_capacity, time_window, depot,
        construction_detail::TimeInsertionRule::solomon_i2
    );
}

template<class DistanceMatrix>
std::vector<std::vector<int>> solomon_i3_routes(
    const DistanceMatrix& distance,
    const std::vector<long double>& demand,
    long double vehicle_capacity,
    const std::vector<RoutingTimeWindow>& time_window,
    std::size_t depot = 0
) {
    return construction_detail::time_window_insertion_routes(
        distance, demand, vehicle_capacity, time_window, depot,
        construction_detail::TimeInsertionRule::solomon_i3
    );
}

}  // namespace approximate::routing

#endif  // CPPLIB_SRC_APPROXIMATE_ROUTING_VEHICLE_ROUTING_CONSTRUCTION_HPP_INCLUDED
