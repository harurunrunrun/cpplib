#ifndef CPPLIB_SRC_APPROXIMATE_SET_COVER_GREEDY_MAX_COVERAGE_HPP_INCLUDED
#define CPPLIB_SRC_APPROXIMATE_SET_COVER_GREEDY_MAX_COVERAGE_HPP_INCLUDED

#include <cstddef>
#include <vector>

#include "detail/set_system.hpp"

namespace approximate::set_cover {

struct MaxCoverageResult {
    std::vector<std::size_t> selected_sets;
    std::vector<std::size_t> covered_elements;
    std::vector<std::size_t> uncovered_elements;
};

[[nodiscard]] inline MaxCoverageResult greedy_max_coverage(
    std::size_t universe_size,
    const std::vector<std::vector<std::size_t>>& sets,
    std::size_t maximum_sets
){
    const detail::SetSystem system = detail::normalize_set_system(universe_size, sets);
    std::vector<bool> covered(universe_size, false);
    MaxCoverageResult result;
    result.selected_sets = detail::select_sets(
        system, covered, maximum_sets, detail::GainEntryLess{}
    );
    result.covered_elements = detail::collect_elements(covered, true);
    result.uncovered_elements = detail::collect_elements(covered, false);
    return result;
}

}  // namespace approximate::set_cover

#endif  // CPPLIB_SRC_APPROXIMATE_SET_COVER_GREEDY_MAX_COVERAGE_HPP_INCLUDED
