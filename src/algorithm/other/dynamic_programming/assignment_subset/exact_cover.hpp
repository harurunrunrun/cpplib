#ifndef CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_ASSIGNMENT_SUBSET_EXACT_COVER_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_ASSIGNMENT_SUBSET_EXACT_COVER_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <limits>
#include <numeric>
#include <optional>
#include <span>
#include <stdexcept>
#include <vector>

namespace exact_cover_detail{

inline constexpr int nested_column_limit = 4096;

template<bool Nested>
class ColumnRows{
    std::vector<std::vector<int>> nested_rows_;
    std::vector<std::size_t> offsets_;
    std::vector<int> rows_;

public:
    ColumnRows(
        int column_count,
        const std::vector<std::vector<int>>& input_rows
    ):
        nested_rows_(Nested ? static_cast<std::size_t>(column_count) : 0),
        offsets_(Nested ? 0 : static_cast<std::size_t>(column_count) + 1){
        std::vector<int> last_row(
            static_cast<std::size_t>(column_count), -1
        );
        for(int row_id = 0;
            row_id < static_cast<int>(input_rows.size()); ++row_id){
            for(int column: input_rows[static_cast<std::size_t>(row_id)]){
                if(column < 0 || column >= column_count)[[unlikely]]{
                    throw std::runtime_error(
                        "library assertion fault: column out of range "
                        "(exact_cover)."
                    );
                }
                if(last_row[static_cast<std::size_t>(column)] == row_id)
                    [[unlikely]]{
                    throw std::runtime_error(
                        "library assertion fault: duplicate column in a row "
                        "(exact_cover)."
                    );
                }
                last_row[static_cast<std::size_t>(column)] = row_id;
                if constexpr(Nested){
                    nested_rows_[static_cast<std::size_t>(column)]
                        .push_back(row_id);
                }else{
                    ++offsets_[static_cast<std::size_t>(column) + 1];
                }
            }
        }
        if constexpr(!Nested){
            std::partial_sum(offsets_.begin(), offsets_.end(), offsets_.begin());
            rows_.resize(offsets_.back());
            for(int row_id = 0;
                row_id < static_cast<int>(input_rows.size()); ++row_id){
                for(int column: input_rows[static_cast<std::size_t>(row_id)]){
                    const std::size_t index = static_cast<std::size_t>(column);
                    rows_[offsets_[index]++] = row_id;
                }
            }
            std::move_backward(
                offsets_.begin(), offsets_.end() - 1, offsets_.end()
            );
            offsets_.front() = 0;
        }
    }

    std::span<const int> operator[](int column) const{
        const std::size_t index = static_cast<std::size_t>(column);
        if constexpr(Nested) return nested_rows_[index];
        else{
            const std::size_t begin = offsets_[index];
            return std::span<const int>(rows_).subspan(
                begin, offsets_[index + 1] - begin
            );
        }
    }
};

template<class ColumnRowsType>
std::optional<std::vector<int>> solve(
    int column_count,
    const std::vector<std::vector<int>>& rows,
    const ColumnRowsType& column_rows
){
    std::vector<unsigned char> covered(
        static_cast<std::size_t>(column_count), 0
    );
    // conflict[r]: number of covered columns in row r (r is usable iff 0).
    // active[c]: number of usable rows containing column c.
    std::vector<int> conflict(rows.size(), 0);
    std::vector<std::size_t> active(static_cast<std::size_t>(column_count));
    for(int column = 0; column < column_count; ++column){
        active[static_cast<std::size_t>(column)] = column_rows[column].size();
    }
    std::vector<int> solution;
    const auto cover_row = [&](int row_id){
        for(int column: rows[static_cast<std::size_t>(row_id)]){
            covered[static_cast<std::size_t>(column)] = 1;
            for(int other: column_rows[column]){
                if(conflict[static_cast<std::size_t>(other)]++ != 0) continue;
                for(int other_column: rows[static_cast<std::size_t>(other)]){
                    --active[static_cast<std::size_t>(other_column)];
                }
            }
        }
    };
    const auto uncover_row = [&](int row_id){
        for(int column: rows[static_cast<std::size_t>(row_id)]){
            covered[static_cast<std::size_t>(column)] = 0;
            for(int other: column_rows[column]){
                if(--conflict[static_cast<std::size_t>(other)] != 0) continue;
                for(int other_column: rows[static_cast<std::size_t>(other)]){
                    ++active[static_cast<std::size_t>(other_column)];
                }
            }
        }
    };
    const auto search = [&](const auto& self) -> bool {
        int selected_column = -1;
        std::size_t selected_count = rows.size() + 1;
        for(int column = 0; column < column_count; ++column){
            if(covered[static_cast<std::size_t>(column)] != 0) continue;
            const std::size_t count = active[static_cast<std::size_t>(column)];
            if(count == 0) return false;
            if(count < selected_count){
                selected_count = count;
                selected_column = column;
            }
        }
        if(selected_column == -1) return true;

        for(int row_id: column_rows[selected_column]){
            if(conflict[static_cast<std::size_t>(row_id)] != 0) continue;
            cover_row(row_id);
            solution.push_back(row_id);
            if(self(self)) return true;
            solution.pop_back();
            uncover_row(row_id);
        }
        return false;
    };
    if(!search(search)) return std::nullopt;
    return solution;
}

}  // namespace exact_cover_detail

inline std::optional<std::vector<int>> exact_cover(
    int column_count,
    const std::vector<std::vector<int>>& rows
){
    if(column_count < 0)[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: negative column count (exact_cover)."
        );
    }
    if(rows.size() > static_cast<std::size_t>(
        std::numeric_limits<int>::max()
    ))[[unlikely]]{
        throw std::length_error("too many rows (exact_cover)");
    }
    if(column_count <= exact_cover_detail::nested_column_limit){
        return exact_cover_detail::solve(
            column_count, rows,
            exact_cover_detail::ColumnRows<true>(column_count, rows)
        );
    }
    return exact_cover_detail::solve(
        column_count, rows,
        exact_cover_detail::ColumnRows<false>(column_count, rows)
    );
}

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_ASSIGNMENT_SUBSET_EXACT_COVER_HPP_INCLUDED
