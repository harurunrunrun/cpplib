#ifndef CPPLIB_SRC_ALGORITHM_OTHER_UTILITY_SMAWK_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_UTILITY_SMAWK_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <functional>
#include <ranges>
#include <stdexcept>
#include <utility>
#include <vector>

namespace smawk_internal{

template<class Value>
class Solver{
    Value value;
    std::vector<int> answer;

    bool strictly_better(int row, int candidate, int current){
        return std::invoke(value, row, candidate)
            < std::invoke(value, row, current);
    }

    void solve(std::size_t first, std::size_t stride, std::size_t rows, const auto& columns){
        const auto row_at = [&](std::size_t index){
            return static_cast<int>(first + index * stride);
        };
        std::vector<int> reduced;
        reduced.reserve(std::min(rows, static_cast<std::size_t>(columns.size())));
        for(int column: columns){
            while(!reduced.empty()){
                const int row = row_at(reduced.size() - 1);
                if(!strictly_better(row, column, reduced.back())) break;
                reduced.pop_back();
            }
            if(reduced.size() < rows) reduced.push_back(column);
        }

        if(rows > 1) solve(first + stride, 2 * stride, rows / 2, reduced);

        std::size_t left = 0;
        for(std::size_t index = 0; index < rows; index += 2){
            const int row = row_at(index);
            std::size_t right = reduced.size() - 1;
            if(index + 1 < rows){
                const int boundary = answer[row_at(index + 1)];
                right = left;
                while(reduced[right] != boundary) ++right;
            }

            std::size_t best = left;
            for(std::size_t position = left + 1; position <= right; ++position){
                if(strictly_better(row, reduced[position], reduced[best])){
                    best = position;
                }
            }
            answer[row] = reduced[best];
            left = right;
        }
    }

public:
    Solver(int row_count, Value value_):
        value(std::move(value_)),
        answer(static_cast<std::size_t>(row_count), -1){}

    std::vector<int> run(int column_count) &&{
        solve(0, 1, answer.size(), std::views::iota(0, column_count));
        return std::move(answer);
    }
};

} // namespace smawk_internal

// Returns the leftmost minimum column of every row of a totally monotone
// matrix. value(row, column) is evaluated lazily.
template<class Value>
std::vector<int> smawk_row_minima(int row_count, int column_count, Value value){
    if(row_count < 0 || column_count < 0)[[unlikely]]{
        throw std::invalid_argument("smawk dimensions must be nonnegative");
    }
    if(row_count == 0) return {};
    if(column_count == 0)[[unlikely]]{
        throw std::invalid_argument("a nonempty SMAWK matrix needs a column");
    }
    return smawk_internal::Solver<Value>(row_count, std::move(value)).run(column_count);
}

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_UTILITY_SMAWK_HPP_INCLUDED
