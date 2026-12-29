// competitive-verifier: STANDALONE

#include <cstddef>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <vector>

#include "../../src/approximate/set_cover/greedy_max_coverage.hpp"
#include "../../src/approximate/set_cover/greedy_set_cover.hpp"
#include "../../src/approximate/set_cover/detail/set_system.hpp"

namespace {

void print_vector(const std::vector<std::size_t>& values){
    std::cout << values.size();
    for(const std::size_t value : values) std::cout << ' ' << value;
}

}  // namespace

int main(){
    using namespace approximate::set_cover;
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    const auto system = detail::normalize_set_system(
        3, {{2, 1, 2}, {1}}
    );
    if(system.sets != std::vector<std::vector<std::size_t>>{
        {1, 2}, {1}
    }){
        return 2;
    }
    if(system.incidence != std::vector<std::vector<std::size_t>>{
        {}, {0, 1}, {0}
    }){
        return 2;
    }
    if(detail::collect_elements(
        std::vector<bool>{true, false, true}, false
    ) != std::vector<std::size_t>{1}) return 2;

    bool rejected = false;
    try{
        static_cast<void>(greedy_set_cover(1, {{1}}));
    }catch(const std::out_of_range&){
        rejected = true;
    }
    if(!rejected) return 2;
    rejected = false;
    try{
        static_cast<void>(greedy_weighted_set_cover<long long>(1, {{0}}, {-1}));
    }catch(const std::invalid_argument&){
        rejected = true;
    }
    if(!rejected) return 3;
    const long double maximum = std::numeric_limits<long double>::max();
    const SetCoverResult floating_boundary = greedy_weighted_set_cover<long double>(
        2,
        {{0, 1}, {0, 1}},
        {maximum, maximum * 0.75L}
    );
    if(floating_boundary.selected_sets != std::vector<std::size_t>{1}) return 4;
    if(!floating_boundary.covers_universe()) return 4;
    if(greedy_set_cover(2, {{0}}).covers_universe()) return 4;

    // The gain of set 1 drops twice before it is selected. Set 3 becomes redundant.
    const std::vector<std::vector<std::size_t>> overlap{
        {3, 1, 0, 2, 1}, {3, 2, 4, 5}, {4, 6, 7}, {6, 7}, {}
    };
    const auto cover = greedy_set_cover(9, overlap);
    if(cover.selected_sets != std::vector<std::size_t>{0, 2, 1}
       || cover.uncovered_elements != std::vector<std::size_t>{8}) return 4;
    const auto limited = greedy_max_coverage(9, overlap, 2);
    if(limited.selected_sets != std::vector<std::size_t>{0, 2}
       || limited.uncovered_elements != std::vector<std::size_t>{5, 8}) return 4;
    const auto zero_weight = greedy_weighted_set_cover<int>(9, overlap, {0, 0, 1, 1, 0});
    if(zero_weight.selected_sets != std::vector<std::size_t>{0, 1, 2}) return 4;

    std::size_t query_count = 0;
    std::cin >> query_count;
    while(query_count-- > 0){
        std::size_t universe_size = 0;
        std::size_t set_count = 0;
        std::size_t budget = 0;
        std::cin >> universe_size >> set_count >> budget;
        std::vector<long long> weights(set_count);
        for(long long& weight : weights) std::cin >> weight;
        std::vector<std::vector<std::size_t>> sets(set_count);
        for(auto& set : sets){
            std::size_t size = 0;
            std::cin >> size;
            set.resize(size);
            for(std::size_t& element : set) std::cin >> element;
        }
        const SetCoverResult unweighted = greedy_set_cover(universe_size, sets);
        const SetCoverResult weighted = greedy_weighted_set_cover(universe_size, sets, weights);
        const MaxCoverageResult coverage = greedy_max_coverage(universe_size, sets, budget);
        if(unweighted.covers_universe() != unweighted.uncovered_elements.empty()) return 5;
        if(weighted.covers_universe() != weighted.uncovered_elements.empty()) return 5;
        print_vector(unweighted.selected_sets);
        std::cout << " | ";
        print_vector(unweighted.uncovered_elements);
        std::cout << " | ";
        print_vector(weighted.selected_sets);
        std::cout << " | ";
        print_vector(weighted.uncovered_elements);
        std::cout << " | ";
        print_vector(coverage.selected_sets);
        std::cout << " | ";
        print_vector(coverage.covered_elements);
        std::cout << " | ";
        print_vector(coverage.uncovered_elements);
        std::cout << '\n';
    }
}
