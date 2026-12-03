#ifndef CPPLIB_SRC_ALGORITHM_STRING_SEQUENCE_PREFIX_SUBSTRING_LCS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_STRING_SEQUENCE_PREFIX_SUBSTRING_LCS_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <numeric>
#include <stdexcept>
#include <string_view>
#include <vector>

struct PrefixSubstringLcsQuery{
    int prefix_length;
    int left;
    int right;
};

namespace prefix_substring_lcs_internal{

inline void distribute_queries(const std::vector<PrefixSubstringLcsQuery>& queries,
                              const std::vector<int>& source, std::vector<int>& destination,
                              std::vector<std::size_t>& offsets, int PrefixSubstringLcsQuery::*key){
    std::fill(offsets.begin(), offsets.end(), 0);
    for(const auto& query: queries) ++offsets[query.*key];
    std::size_t start = 0;
    for(auto& offset: offsets){
        const auto count = offset;
        offset = start;
        start += count;
    }
    for(int index: source) destination[offsets[queries[index].*key]++] = index;
}

} // namespace prefix_substring_lcs_internal

inline std::vector<int> prefix_substring_lcs(
    std::string_view first,
    std::string_view second,
    const std::vector<PrefixSubstringLcsQuery>& queries
){
    const int m = static_cast<int>(first.size());
    const int n = static_cast<int>(second.size());
    std::vector<int> order(queries.size());
    std::iota(order.begin(), order.end(), 0);
    int largest_key = 0;
    for(const auto& q: queries){
        if(q.prefix_length < 0 || q.prefix_length > m ||
           q.left < 0 || q.right < q.left || q.right > n){
            throw std::out_of_range("prefix_substring_lcs: invalid query");
        }
        largest_key = std::max({largest_key, q.prefix_length, q.left});
    }
    const auto key_count = static_cast<std::size_t>(largest_key) + 1;
    if(queries.size() >= 1024 && key_count <= queries.size()){
        std::vector<int> scratch(queries.size());
        std::vector<std::size_t> offsets(key_count);
        prefix_substring_lcs_internal::distribute_queries(
            queries, order, scratch, offsets, &PrefixSubstringLcsQuery::left);
        prefix_substring_lcs_internal::distribute_queries(
            queries, scratch, order, offsets, &PrefixSubstringLcsQuery::prefix_length);
    }else{
        std::sort(order.begin(), order.end(), [&](int a, int b){
            const auto& x = queries[a];
            const auto& y = queries[b];
            return x.prefix_length != y.prefix_length
                ? x.prefix_length < y.prefix_length : x.left < y.left;
        });
    }
    std::vector<int> seaweed(n), position_by_label(n), fenwick(static_cast<std::size_t>(n) + 1);
    std::vector<int> answer(queries.size());
    std::iota(seaweed.begin(), seaweed.end(), 0);
    int row = 0;
    for(std::size_t begin = 0; begin < order.size();){
        const auto& first_query = queries[order[begin]];
        const int prefix = first_query.left == first_query.right ? 0 : first_query.prefix_length;
        if(prefix == 0){
            ++begin;
            continue;
        }
        while(row < prefix){
            int incoming = -row-1;
            for(int column = 0; column < n; ++column){
                if(first[row] == second[column] || incoming > seaweed[column])
                    std::swap(incoming, seaweed[column]);
            }
            ++row;
        }
        // Negative labels are active for every possible left endpoint.
        std::fill(position_by_label.begin(), position_by_label.end(), -1);
        for(int column = 0; column < n; ++column){
            const int label = seaweed[column];
            fenwick[column + 1] = label < 0;
            if(label >= 0) position_by_label[label] = column;
        }
        for(std::size_t index = 1; index < fenwick.size(); ++index){
            const auto parent = index + (index & -index);
            if(parent < fenwick.size()) fenwick[parent] += fenwick[index];
        }
        int activated = 0;
        while(begin < order.size() && queries[order[begin]].prefix_length == prefix){
            const auto& q = queries[order[begin]];
            while(activated < q.left){
                const int column = position_by_label[activated++];
                if(column < 0) continue;
                for(auto index = static_cast<std::size_t>(column) + 1;
                    index < fenwick.size(); index += index & -index){
                    ++fenwick[index];
                }
            }
            // Labels never exceed their column, so all columns before q.left are active.
            int count = 0;
            for(int index = q.right; index > 0; index -= index & -index) count += fenwick[index];
            answer[order[begin++]] = count - q.left;
        }
    }
    return answer;
}

#endif  // CPPLIB_SRC_ALGORITHM_STRING_SEQUENCE_PREFIX_SUBSTRING_LCS_HPP_INCLUDED
