#ifndef CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_PROFILE_GRID_MAXIMUM_DOWNWARD_GRID_PATH_SUM_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_PROFILE_GRID_MAXIMUM_DOWNWARD_GRID_PATH_SUM_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <vector>

inline long long maximum_downward_grid_path_sum(
    const std::vector<std::vector<int>>& grid
){
    if(grid.empty()) return 0;
    const std::size_t width = grid.front().size();
    if(width == 0) return 0;
    for(const auto& row: grid){
        if(row.size() != width)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: nonrectangular grid "
                "(maximum_downward_grid_path_sum)."
            );
        }
    }
    if(grid.size() == 1){
        return *std::max_element(grid.front().begin(), grid.front().end());
    }
    if(width <= 2){
        // Every column of the next row is reachable.
        long long sum = 0;
        for(const auto& row: grid) sum += std::max(row.front(), row.back());
        return sum;
    }
    std::vector<long long> dp(grid.front().begin(), grid.front().end());
    for(std::size_t row = 1; row < grid.size(); ++row){
        const auto& cells = grid[row];
        long long left = dp[0];
        std::size_t i = 0;
        // Adjacent destinations share two predecessors. Save the last
        // overwritten value for the next pair before updating in place.
        for(; i + 2 < width; i += 2){
            const long long middle = std::max(dp[i], dp[i + 1]);
            dp[i] = std::max(left, middle) + cells[i];
            left = dp[i + 1];
            dp[i + 1] = std::max(middle, dp[i + 2]) + cells[i + 1];
        }
        if(i + 1 < width){
            const long long middle = std::max(dp[i], dp[i + 1]);
            dp[i] = std::max(left, middle) + cells[i];
            dp[i + 1] = middle + cells[i + 1];
        }else{
            dp[i] = std::max(left, dp[i]) + cells[i];
        }
    }
    return *std::max_element(dp.begin(), dp.end());
}

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_PROFILE_GRID_MAXIMUM_DOWNWARD_GRID_PATH_SUM_HPP_INCLUDED
