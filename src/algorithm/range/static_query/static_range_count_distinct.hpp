#ifndef CPPLIB_SRC_ALGORITHM_RANGE_STATIC_QUERY_STATIC_RANGE_COUNT_DISTINCT_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_RANGE_STATIC_QUERY_STATIC_RANGE_COUNT_DISTINCT_HPP_INCLUDED

#include "../../../structure/array/static_or_vector.hpp"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <stdexcept>
#include <unordered_map>
#include <vector>

#include "../../../structure/wavelet_matrix/static/wavelet_matrix.hpp"

template<
    class T,
    int MAX_SIZE = -1,
    class Hash = std::hash<T>,
    class KeyEqual = std::equal_to<T>
>
class StaticRangeCountDistinct{
    static_assert(MAX_SIZE >= -1);

    int n_;
    bool single_value_ = false;
    std::unique_ptr<FullyIndexableDictionary<MAX_SIZE>> repeat_positions_;
    std::optional<WaveletMatrix<int, MAX_SIZE>> previous_occurrence_;

    static int checked_size(const std::vector<T>& values){
        if(values.size() > static_cast<std::size_t>(MAX_SIZE))[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: range violation "
                "(StaticRangeCountDistinct constructor)."
            );
        }
        return cpplib_detail::checked_int_size(values.size());
    }

    void check_range(int left, int right) const{
        if(left < 0 || right < left || n_ < right)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: range violation "
                "(StaticRangeCountDistinct::count)."
            );
        }
    }

public:
    explicit StaticRangeCountDistinct(const std::vector<T>& values): n_(checked_size(values)){
        if(n_ <= 1) return;
        std::vector<int> previous;
        {
            std::unordered_map<T, int, Hash, KeyEqual> last;
            constexpr int initial_entries = 4096;
            last.reserve(std::min(n_, initial_entries));
            for(int index = 0; index < n_; ++index){
                auto [iterator, inserted] = last.try_emplace(values[index], index);
                if(inserted){
                    if(n_ > initial_entries && last.size() == initial_entries) last.reserve(n_);
                    continue;
                }
                if(!repeat_positions_){
                    repeat_positions_ = std::make_unique<FullyIndexableDictionary<MAX_SIZE>>(n_);
                }
                repeat_positions_->set(index);
                previous.push_back(iterator->second);
                iterator->second = index;
            }
            single_value_ = last.size() == 1;
        }
        if(single_value_) repeat_positions_.reset();
        if(!repeat_positions_) return;
        repeat_positions_->build();
        previous_occurrence_.emplace(previous);
    }

    int size() const noexcept{ return n_; }

    int count(int left, int right) const{
        check_range(left, right);
        if(single_value_) return left != right;
        if(!repeat_positions_) return right - left;
        const int repeated_left = repeat_positions_->rank(true, left);
        const int repeated_right = repeat_positions_->rank(true, right);
        // Only occurrences whose predecessor lies in the query duplicate a value.
        const int repeated_in_range = repeated_right - repeated_left
            - previous_occurrence_->range_freq(repeated_left, repeated_right, left);
        return right - left - repeated_in_range;
    }

    int count_distinct(int left, int right) const{ return count(left, right); }
};

#endif  // CPPLIB_SRC_ALGORITHM_RANGE_STATIC_QUERY_STATIC_RANGE_COUNT_DISTINCT_HPP_INCLUDED
