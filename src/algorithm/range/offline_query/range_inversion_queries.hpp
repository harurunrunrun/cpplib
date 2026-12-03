#ifndef CPPLIB_SRC_ALGORITHM_RANGE_OFFLINE_QUERY_RANGE_INVERSION_QUERIES_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_RANGE_OFFLINE_QUERY_RANGE_INVERSION_QUERIES_HPP_INCLUDED

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../../../structure/array/static_or_vector.hpp"

namespace range_inversion_queries_detail{

struct Query{
    int left, right, index, block;
};

inline void fenwick_sweep(
    const std::vector<int>& ranks, const std::vector<Query>& queries, int distinct,
    std::vector<long long>& answer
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
}

inline void prefix_sweep(
    const std::vector<int>& ranks, const std::vector<Query>& queries, int distinct, int block_bits,
    std::vector<long long>& answer
){
    struct Event{
        int previous, current, query_index;
        bool left;
    };
    // Track pairs with i < left, j < right and rank[i] > rank[j].
    const auto visit_moves = [&](auto visit){
        int left = 0, right = 0;
        for(const auto& query: queries){
            if(left != query.left) visit(right, Event{left, query.left, query.index, true});
            if(right != query.right) visit(query.left, Event{right, query.right, query.index, false});
            left = query.left;
            right = query.right;
        }
    };
    std::vector<std::size_t> event_end(ranks.size() + 2);
    visit_moves([&](int prefix, const Event&){ ++event_end[static_cast<std::size_t>(prefix) + 1]; });
    std::partial_sum(event_end.begin(), event_end.end(), event_end.begin());
    std::vector<Event> events(event_end.back());
    visit_moves([&](int prefix, const Event& event){
        events[event_end[prefix]++] = event;
    });

    const std::size_t block_size = std::size_t{1} << block_bits;
    std::vector<int> within_block(static_cast<std::size_t>(distinct) + 1);
    std::vector<int> before_block((distinct >> block_bits) + 1);
    const auto count_less = [&](int rank){
        return before_block[rank >> block_bits] + within_block[rank];
    };
    std::vector<long long> inversions(ranks.size() + 1), increasing(ranks.size() + 1);
    std::size_t next_event = 0;
    const int n = static_cast<int>(ranks.size());
    for(int prefix = 0; ; ++prefix){
        while(next_event < event_end[prefix]){
            const Event& event = events[next_event++];
            const auto [first, last] = std::minmax(event.previous, event.current);
            long long count = 0;
            if(event.left){
                for(int i = first; i < last; ++i) count += count_less(ranks[i]);
            }else{
                for(int i = first; i < last; ++i) count += prefix - count_less(ranks[i] + 1);
            }
            answer[event.query_index] += event.previous < event.current ? count : -count;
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
    for(const auto& [left, right]: ranges){
        if(left < 0 || left > right || right > n) throw std::out_of_range("range inversion interval");
    }
    std::vector<long long> answer(ranges.size());
    if(n < 2) return answer;
    std::vector<Query> queries;
    queries.reserve(ranges.size());
    for(int i = 0; i < q; ++i){
        const auto [l, r] = ranges[i];
        if(r - l < 2) continue;
        if(r - l <= 16){
            for(int right = l + 1; right < r; ++right){
                for(int left = l; left < right; ++left) answer[i] += values[right] < values[left];
            }
        }else{
            queries.push_back({l, r, i, 0});
        }
    }
    if(queries.empty() || std::is_sorted(values.begin(), values.end())) return answer;
    const auto nondecreasing = [](const T& left, const T& right){ return !(right < left); };
    if(std::adjacent_find(values.begin(), values.end(), nondecreasing) == values.end()){
        for(const auto& query: queries){
            const long long length = query.right - query.left;
            answer[query.index] = length * (length - 1) / 2;
        }
        return answer;
    }

    std::vector<int> ranks(values.size());
    int distinct = 1;
    {
        std::vector<int> order(values.size());
        std::iota(order.begin(), order.end(), 0);
        std::sort(order.begin(), order.end(), [&](int left, int right){ return values[left] < values[right]; });
        for(int i = 1; i < n; ++i){
            if(!(values[order[i - 1]] == values[order[i]])) ++distinct;
            ranks[order[i]] = distinct - 1;
        }
    }
    const int block_width = std::max(1, static_cast<int>(n / std::sqrt(queries.size())));
    for(auto& query: queries) query.block = query.left / block_width;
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
        range_inversion_queries_detail::fenwick_sweep(ranks, queries, distinct, answer);
    }else{
        range_inversion_queries_detail::prefix_sweep(ranks, queries, distinct, block_bits, answer);
    }
    return answer;
}

#endif  // CPPLIB_SRC_ALGORITHM_RANGE_OFFLINE_QUERY_RANGE_INVERSION_QUERIES_HPP_INCLUDED
