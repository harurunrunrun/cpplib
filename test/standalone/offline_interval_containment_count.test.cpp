// competitive-verifier: STANDALONE

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <limits>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../../src/algorithm/other/offline_query/range_count/offline_interval_containment_count.hpp"

void check_boundaries(){
    OfflineIntervalContainmentCount<> solver;
    assert(solver.solve().empty());
    const auto first = solver.count_containing(2, 4);
    assert(first == 0);
    assert(solver.solve() == std::vector<std::size_t>{0});

    // Initial intervals also apply to previously registered queries.
    solver.add_initial_interval(1, 4);
    solver.add_initial_interval(2, 4);
    solver.add_initial_interval(2, 4);
    solver.add_initial_interval(2, 3);
    solver.add_initial_interval(3, 5);
    const auto second = solver.count_contained_in(2, 4);
    assert(second == 1);
    solver.add_interval(2, 2);
    solver.count_contained_in(2, 4);
    solver.count_containing(2, 2);
    solver.count_contained_in(2, 2);
    solver.count_containing(0, 6);
    const std::vector<std::size_t> expected = {3, 3, 4, 5, 1, 0};
    assert(solver.query_count() == expected.size());
    assert(solver.solve() == expected);
    assert(solver.solve() == expected);

    constexpr auto low = std::numeric_limits<long long>::min();
    constexpr auto high = std::numeric_limits<long long>::max();
    OfflineIntervalContainmentCount<> extremes;
    extremes.add_initial_interval(low, high);
    extremes.add_interval(high, high);
    extremes.count_contained_in(low, high);
    extremes.count_containing(low, high);
    extremes.count_containing(high, high);
    extremes.count_contained_in(low, low);
    assert((extremes.solve() == std::vector<std::size_t>{2, 1, 2, 0}));

    OfflineIntervalContainmentCount<double> real;
    real.add_interval(-0.5, 1.25);
    real.count_containing(0.125, 1.0);
    real.count_contained_in(-0.5, 1.0);
    assert((real.solve() == std::vector<std::size_t>{1, 0}));
}

void check_reversed(){
    OfflineIntervalContainmentCount<> solver;
    const auto rejects = [](auto operation){
        try{
            operation();
        }catch(const std::invalid_argument&){
            return true;
        }
        return false;
    };
    assert(rejects([&]{ solver.add_initial_interval(2, 1); }));
    assert(rejects([&]{ solver.add_interval(2, 1); }));
    assert(rejects([&]{ solver.count_contained_in(2, 1); }));
    assert(rejects([&]{ solver.count_containing(2, 1); }));
    assert(solver.query_count() == 0);
    solver.count_contained_in(0, 3);
    assert(solver.solve() == std::vector<std::size_t>{0});
}

void check_random(){
    std::mt19937 rng(489);
    for(int width: {5, 1000}){
        std::uniform_int_distribution<int> endpoint(-width, width);
        OfflineIntervalContainmentCount<int> solver;
        std::vector<std::pair<int, int>> intervals;
        std::vector<std::size_t> expected;
        for(int i = 0; i < 1500; ++i){
            int l = endpoint(rng), r = endpoint(rng);
            if(r < l) std::swap(l, r);
            if(i < 100 || rng() % 3 == 0){
                if(i < 100) solver.add_initial_interval(l, r);
                else solver.add_interval(l, r);
                intervals.emplace_back(l, r);
            }else{
                const bool inside = rng() % 2 == 0;
                const auto id = inside ? solver.count_contained_in(l, r)
                                       : solver.count_containing(l, r);
                assert(id == expected.size());
                std::size_t count = 0;
                for(auto [a, b]: intervals){
                    count += inside ? (l <= a && b <= r) : (a <= l && r <= b);
                }
                expected.push_back(count);
            }
        }
        assert(solver.solve() == expected);
    }
}

int main(){
    check_boundaries();
    check_reversed();
    check_random();
}
