#ifndef CPPLIB_SRC_ALGORITHM_RANGE_OFFLINE_QUERY_RANGE_INVERSION_QUERIES_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_RANGE_OFFLINE_QUERY_RANGE_INVERSION_QUERIES_HPP_INCLUDED

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../../../structure/array/static_or_vector.hpp"

namespace range_inversion_queries_detail{

struct Query{
    int left, right, index, block;
};

inline std::vector<long long> fenwick_sweep(
    const std::vector<int>& ranks, const std::vector<Query>& queries, int distinct
){
    std::vector<int> bit(static_cast<std::size_t>(distinct) + 1);
    const auto prefix = [&](int x){
        int count = 0;
        for(; x; x -= x & -x) count += bit[x];
        return count;
    };
    const auto add = [&](int x, int delta){
        for(std::size_t i = static_cast<std::size_t>(x) + 1; i < bit.size(); i += i & -i){
            bit[i] += delta;
        }
    };
    int left = 0, right = 0;
    long long inversions = 0;
    std::vector<long long> answer(queries.size());
    for(const auto& query: queries){
        while(left > query.left){
            const int x = ranks[--left];
            inversions += prefix(x);
            add(x, 1);
        }
        while(right < query.right){
            const int x = ranks[right];
            inversions += right - left - prefix(x + 1);
            add(x, 1);
            ++right;
        }
        while(left < query.left){
            const int x = ranks[left++];
            add(x, -1);
            inversions -= prefix(x);
        }
        while(right > query.right){
            const int x = ranks[--right];
            add(x, -1);
            inversions -= right - left - prefix(x + 1);
        }
        answer[query.index] = inversions;
    }
    return answer;
}

inline std::vector<long long> prefix_sweep(
    const std::vector<int>& ranks, const std::vector<Query>& queries, int distinct, int block_bits
){
    struct Event{
        int prefix, previous, current, query_index;
        bool left;
    };
    // Track pairs with i < left, j < right and rank[i] > rank[j].
    std::vector<Event> events;
    events.reserve(2 * queries.size());
    int left = 0, right = 0;
    for(const auto& query: queries){
        if(left != query.left) events.push_back({right, left, query.left, query.index, true});
        if(right != query.right) events.push_back({query.left, right, query.right, query.index, false});
        left = query.left;
        right = query.right;
    }
    std::sort(events.begin(), events.end(), [](const Event& a, const Event& b){
        return a.prefix < b.prefix;
    });

    const std::size_t block_size = std::size_t{1} << block_bits;
    std::vector<int> within_block(static_cast<std::size_t>(distinct) + 1);
    std::vector<int> before_block((distinct >> block_bits) + 1);
    const auto count_less = [&](int rank){
        return before_block[rank >> block_bits] + within_block[rank];
    };
    std::vector<long long> inversions(ranks.size() + 1), increasing(ranks.size() + 1);
    std::vector<long long> answer(queries.size());
    auto event = events.begin();
    const int n = static_cast<int>(ranks.size());
    for(int prefix = 0; ; ++prefix){
        while(event != events.end() && event->prefix == prefix){
            const auto [first, last] = std::minmax(event->previous, event->current);
            long long count = 0;
            if(event->left){
                for(int i = first; i < last; ++i) count += count_less(ranks[i]);
            }else{
                for(int i = first; i < last; ++i) count += prefix - count_less(ranks[i] + 1);
            }
            answer[event->query_index] += event->previous < event->current ? count : -count;
            ++event;
        }
        if(prefix == n) break;
        const int rank = ranks[prefix];
        inversions[prefix + 1] = inversions[prefix] + prefix - count_less(rank + 1);
        increasing[prefix + 1] = increasing[prefix] + count_less(rank);

        const std::size_t block = rank >> block_bits;
        const std::size_t end = std::min((block + 1) * block_size, within_block.size());
        for(std::size_t i = static_cast<std::size_t>(rank) + 1; i < end; ++i) ++within_block[i];
        for(std::size_t i = block + 1; i < before_block.size(); ++i) ++before_block[i];
    }

    long long crossing = 0;
    for(const auto& query: queries){
        crossing += answer[query.index];
        // Within [0,left), crossings count all unequal pairs, including increasing ones.
        answer[query.index] = inversions[query.right] + increasing[query.left] - crossing;
    }
    return answer;
}

}  // namespace range_inversion_queries_detail

template<class T>
std::vector<long long> range_inversion_queries(
    const std::vector<T>& values, const std::vector<std::pair<int, int>>& ranges
){
    using range_inversion_queries_detail::Query;
    if(ranges.empty()) return {};
    const int n = cpplib_detail::checked_int_size(values.size());
    const int q = cpplib_detail::checked_int_size(ranges.size());
    const int block_width = std::max(1, static_cast<int>(n / std::sqrt(q)));
    std::vector<Query> queries;
    queries.reserve(ranges.size());
    for(int i = 0; i < q; ++i){
        const auto [l, r] = ranges[i];
        if(l < 0 || l > r || r > n) throw std::out_of_range("range inversion interval");
        queries.push_back({l, r, i, l / block_width});
    }
    if(n < 2) return std::vector<long long>(ranges.size());

    std::vector<T> keys = values;
    std::sort(keys.begin(), keys.end());
    keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
    const int distinct = static_cast<int>(keys.size());
    if(distinct < 2) return std::vector<long long>(ranges.size());
    std::vector<int> ranks(values.size());
    for(int i = 0; i < n; ++i){
        ranks[i] = static_cast<int>(std::lower_bound(keys.begin(), keys.end(), values[i]) - keys.begin());
    }
    std::sort(queries.begin(), queries.end(), [](const Query& a, const Query& b){
        if(a.block != b.block) return a.block < b.block;
        return a.block & 1 ? a.right > b.right : a.right < b.right;
    });

    long long moves = 0;
    int left = 0, right = 0;
    for(const auto& query: queries){
        moves += std::abs(query.left - left);
        moves += std::abs(query.right - right);
        left = query.left;
        right = query.right;
    }
    const int rank_bits = std::bit_width(static_cast<unsigned>(distinct));
    const int block_bits = rank_bits / 2;
    const long long sweep_work = static_cast<long long>(n) *
        ((1 << block_bits) + (distinct >> block_bits) + 1);
    if(moves <= sweep_work / rank_bits){
        return range_inversion_queries_detail::fenwick_sweep(ranks, queries, distinct);
    }
    return range_inversion_queries_detail::prefix_sweep(ranks, queries, distinct, block_bits);
}

#endif  // CPPLIB_SRC_ALGORITHM_RANGE_OFFLINE_QUERY_RANGE_INVERSION_QUERIES_HPP_INCLUDED
