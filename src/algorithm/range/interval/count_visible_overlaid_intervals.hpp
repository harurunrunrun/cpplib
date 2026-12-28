#ifndef CPPLIB_SRC_ALGORITHM_RANGE_INTERVAL_COUNT_VISIBLE_OVERLAID_INTERVALS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_RANGE_INTERVAL_COUNT_VISIBLE_OVERLAID_INTERVALS_HPP_INCLUDED

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <memory>
#include <utility>
#include <vector>

#include "../../../structure/array/static_or_vector.hpp"

template<class Coordinate, int MAX_ATOMS = -1>
int count_visible_overlaid_intervals(
    const std::vector<std::pair<Coordinate, Coordinate>>& closed_intervals
){
    if(closed_intervals.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()) / 4)
        throw std::length_error("interval atoms exceed int index range");
    static_assert(MAX_ATOMS == -1 || MAX_ATOMS > 0);
    std::vector<Coordinate> boundaries;
    boundaries.reserve(closed_intervals.size() * 2);
    for(const auto& [left, right]: closed_intervals){
        boundaries.push_back(left);
        boundaries.push_back(right);
    }
    std::sort(boundaries.begin(), boundaries.end());
    boundaries.erase(std::unique(boundaries.begin(), boundaries.end()), boundaries.end());
    if(boundaries.empty()) return 0;
    const std::size_t atom_count = boundaries.size() * 2 - 1;
    if constexpr(MAX_ATOMS != -1){
        if(atom_count > MAX_ATOMS)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (constructor).");
        }
    }
    // Zero marks an uncovered atom. A positive link skips a covered range.
    auto links = std::make_unique<cpplib_detail::StaticOrVector<int, MAX_ATOMS>>(atom_count);
    const int end = static_cast<int>(atom_count);
    const auto uncovered = [&](int index){
        int root = index;
        while(root < end && (*links)[root] != 0) root = (*links)[root];
        while(index != root){
            const int next = (*links)[index];
            (*links)[index] = root;
            index = next;
        }
        return root;
    };

    int visible = 0;
    for(auto it = closed_intervals.rbegin(); it != closed_intervals.rend(); ++it){
        const auto [left, right] = std::minmax(it->first, it->second);
        const int first = static_cast<int>(
            std::lower_bound(boundaries.begin(), boundaries.end(), left)
            - boundaries.begin()
        ) * 2;
        int atom = uncovered(first);
        if(atom == end) continue;
        const int last = static_cast<int>(
            std::lower_bound(boundaries.begin(), boundaries.end(), right)
            - boundaries.begin()
        ) * 2;
        if(atom > last) continue;
        ++visible;
        // Later intervals already cover all skipped atoms.
        const int after = uncovered(last + 1);
        while(atom <= last){
            (*links)[atom] = after;
            atom = uncovered(atom + 1);
        }
    }
    return visible;
}

#endif  // CPPLIB_SRC_ALGORITHM_RANGE_INTERVAL_COUNT_VISIBLE_OVERLAID_INTERVALS_HPP_INCLUDED
