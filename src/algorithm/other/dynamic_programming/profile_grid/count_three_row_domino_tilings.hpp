#ifndef CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_PROFILE_GRID_COUNT_THREE_ROW_DOMINO_TILINGS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_PROFILE_GRID_COUNT_THREE_ROW_DOMINO_TILINGS_HPP_INCLUDED

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>

namespace count_three_row_domino_tilings_internal {
// Each pair of columns admits at least two tilings, independently.
// At width 128 the count therefore reaches at least 2^64.
struct Table {
    std::array<std::uint64_t, 128> counts{};
    int limit = 128;
};

template<int Height>
constexpr Table build_table(){
    static_assert(Height == 3 || Height == 4);
    Table table;
    constexpr int state_count = 1 << Height;
    std::array<std::uint64_t, state_count> dp{};
    dp[0] = table.counts[0] = 1;
    for(int column = 1; column < table.limit; ++column){
        std::array<std::uint64_t, state_count> next{};
        for(int mask = 0; mask < state_count; mask++){
            const auto ways = dp[static_cast<std::size_t>(mask)];
            if(ways == 0) continue;
            auto fill = [&](auto&& self, int row, int occupied, int outgoing) -> void {
                while(row < Height && (occupied & (1 << row))) row++;
                if(row == Height){
                    auto& destination = next[static_cast<std::size_t>(outgoing)];
                    if(destination > std::numeric_limits<std::uint64_t>::max() - ways){
                        table.limit = column;
                    }else{
                        destination += ways;
                    }
                    return;
                }
                if(row + 1 < Height && !(occupied & (1 << (row + 1)))){
                    self(self, row + 2, occupied | (1 << row) | (1 << (row + 1)), outgoing);
                }
                self(self, row + 1, occupied | (1 << row), outgoing | (1 << row));
            };
            fill(fill, 0, mask, 0);
            // Stop on the first overflowing profile, even if next[0] fits.
            if(table.limit == column) return table;
        }
        dp = next;
        table.counts[column] = dp[0];
    }
    return table;
}

template<int Height>
inline std::uint64_t fixed_height(int width){
    if(width < 0)[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: negative width (domino tilings)."
        );
    }
    static constexpr auto table = build_table<Height>();
    if(width >= table.limit)[[unlikely]]{
        throw std::overflow_error(
            "library assertion fault: result overflow (domino tilings)."
        );
    }
    return table.counts[width];
}
} // namespace count_three_row_domino_tilings_internal

inline std::uint64_t count_three_row_domino_tilings(int width){
    return count_three_row_domino_tilings_internal::fixed_height<3>(width);
}

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_PROFILE_GRID_COUNT_THREE_ROW_DOMINO_TILINGS_HPP_INCLUDED
