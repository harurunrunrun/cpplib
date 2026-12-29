#ifndef CPPLIB_SRC_ALGORITHM_RANGE_OFFLINE_QUERY_MAXIMUM_DISTINCT_SUBARRAY_SUMS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_RANGE_OFFLINE_QUERY_MAXIMUM_DISTINCT_SUBARRAY_SUMS_HPP_INCLUDED

#include "../../../structure/array/static_or_vector.hpp"

#include <algorithm>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>

#include "../../../structure/fenwick_tree/fenwick_tree.hpp"
#include "../../../structure/segtree/basic/lazysegtree.hpp"
#include "../../../structure/types/monoid/common_monoids.hpp"

template<class T, int MAX_SIZE = -1>
std::vector<T> maximum_distinct_subarray_sums(
    const std::vector<T>& values,
    const std::vector<std::pair<int, int>>& ranges
){
    struct Query{ int left; int right; int index; };
    const int size = cpplib_detail::checked_int_size(values.size());
    std::vector<Query> queries;
    queries.reserve(ranges.size());
    for(int index = 0; index < cpplib_detail::checked_int_size(ranges.size()); ++index){
        const auto [left, right] = ranges[static_cast<std::size_t>(index)];
        if(left < 0 || right <= left || size < right)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: invalid range "
                "(maximum_distinct_subarray_sums)."
            );
        }
        queries.push_back({left, right - 1, index});
    }
    std::sort(queries.begin(), queries.end(), [](const Query& a, const Query& b){
        return a.right < b.right;
    });
    const int end = queries.empty() ? 0 : queries.back().right + 1;
    std::vector<int> previous(end);
    bool nonnegative = false;
    bool use_hash = true;
    constexpr bool integral = std::is_integral_v<T> && std::is_signed_v<T>
        && sizeof(T) <= sizeof(std::uintmax_t);
    if constexpr(integral){
        // Preserve LazySegtree's size checks even for empty or one-sign queries.
        if(size <= (MAX_SIZE == -1 ? (1 << 29) : MAX_SIZE)){
            if(end == 0) return {};
            const auto [low, high] = std::minmax_element(values.begin(), values.begin() + end);
            if(*high <= 0) return std::vector<T>(ranges.size(), T{});
            nonnegative = *low >= 0;
            // Unsigned subtraction also handles a range spanning both signs.
            const auto base = static_cast<std::uintmax_t>(*low);
            const auto span = static_cast<std::uintmax_t>(*high) - base;
            if(span < values.size() * 2){
                std::vector<int> last(span + 1, -1);
                for(int i = 0; i < end; ++i){
                    const auto offset = static_cast<std::uintmax_t>(values[i]) - base;
                    previous[i] = std::exchange(last[offset], i);
                }
                use_hash = false;
            }
        }
    }
    // Release the last-position table before allocating the tree.
    if(use_hash){
        std::unordered_map<T, int> last;
        last.reserve(static_cast<std::size_t>(end) * 2);
        for(int i = 0; i < end; ++i){
            int& position = last.try_emplace(values[i], -1).first->second;
            previous[i] = std::exchange(position, i);
        }
    }

    std::vector<T> answer(ranges.size());
    int processed = 0;
    if constexpr(integral){
        if(nonnegative){
            // The whole interval is optimal. Count each value only at its
            // latest occurrence, removing its previous contribution first.
            auto sums = std::make_unique<FenwickTree<T, MAX_SIZE>>(end);
            for(const Query& query: queries){
                while(processed <= query.right){
                    const T value = values[processed];
                    const int old = previous[processed];
                    if(old >= 0) sums->add(old, -value);
                    sums->add(processed, value);
                    ++processed;
                }
                answer[query.index] = sums->sum(query.left, query.right + 1);
            }
            return answer;
        }
    }
    std::vector<HistoricalMaxAggregate<T>> initial(
        values.size(),
        {T{}, T{}}
    );
    constexpr AddHistoricalMaxMonoidAct<T> action{};
    auto tree = std::make_unique<LazySegtree<action, MAX_SIZE>>(initial);
    for(const Query& query: queries){
        while(processed <= query.right){
            const T& value = values[static_cast<std::size_t>(processed)];
            tree->apply(previous[processed] + 1, processed + 1, historical_add(value));
            ++processed;
        }
        // Later starts are still zero, and the empty subarray is allowed.
        answer[static_cast<std::size_t>(query.index)] =
            tree->prod(query.left, integral ? size : query.right + 1).historical;
    }
    return answer;
}

#endif  // CPPLIB_SRC_ALGORITHM_RANGE_OFFLINE_QUERY_MAXIMUM_DISTINCT_SUBARRAY_SUMS_HPP_INCLUDED
