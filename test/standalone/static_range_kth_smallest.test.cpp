// competitive-verifier: STANDALONE

#include <algorithm>
#include <cassert>
#include <climits>
#include <cstdint>
#include <iostream>
#include <string>
#include <stdexcept>
#include <vector>

#include "../../src/structure/range_query/value_query/static_range_kth_smallest.hpp"

void self_test(){
    {
        StaticRangeKthSmallest<int, 8> statistics(
            std::vector<int>{INT_MAX, 0, INT_MIN, 0}
        );
        assert(statistics.size() == 4);
        assert(!statistics.empty());
        assert(statistics.kth_smallest(0, 4, 0) == INT_MIN);
        assert(statistics.kth_smallest(0, 4, 3) == INT_MAX);
        assert(statistics.kth_smallest(1, 3, 0) == INT_MIN);
        assert(statistics.kth_smallest(1, 4, 1) == 0);

        for(const auto& query: std::vector<std::vector<int>>{
                {1, 1, 0}, {2, 1, 0}, {-1, 1, 0},
                {0, 5, 0}, {0, 4, -1}, {0, 4, 4}}){
            bool thrown = false;
            try{
                (void)statistics.kth_smallest(query[0], query[1], query[2]);
            }catch(const std::out_of_range&){
                thrown = true;
            }
            assert(thrown);
        }
    }
    {
        StaticRangeKthSmallest<int, 8> empty(std::vector<int>{});
        assert(empty.empty());
        bool thrown = false;
        try{
            (void)empty.kth_smallest(0, 0, 0);
        }catch(const std::out_of_range&){
            thrown = true;
        }
        assert(thrown);
    }
    {
        bool thrown = false;
        try{
            StaticRangeKthSmallest<int, 2> too_large(
                std::vector<int>{1, 2, 3}
            );
            (void)too_large;
        }catch(const std::length_error&){
            thrown = true;
        }
        assert(thrown);
    }
    {
        std::vector<long long> values(1024);
        for(int i = 0; i < 1024; ++i) values[i] = (37 * i) % 1024 - 512;
        StaticRangeKthSmallest<long long> dense(values);
        for(int i = 0; i < 1024; ++i) assert(dense.kth_smallest(0, 1024, i) == i - 512);

        values[0] = LLONG_MAX;
        values[1] = values[2] = LLONG_MIN;
        StaticRangeKthSmallest<long long, 1024> sparse(values);
        assert(sparse.kth_smallest(0, 3, 0) == LLONG_MIN);
        assert(sparse.kth_smallest(0, 3, 1) == LLONG_MIN);
        assert(sparse.kth_smallest(0, 3, 2) == LLONG_MAX);
        for(int i = 0; i < 1024; ++i) assert(sparse.kth_smallest(i, i + 1, 0) == values[i]);
    }
    {
        std::vector<std::uint64_t> values(1024, UINT64_MAX);
        StaticRangeKthSmallest<std::uint64_t> constant(values);
        assert(constant.kth_smallest(1, 1024, 1) == UINT64_MAX);
        values[100] -= 17;
        StaticRangeKthSmallest<std::uint64_t> dense(values);
        assert(dense.kth_smallest(99, 102, 0) == UINT64_MAX - 17);
        assert(dense.kth_smallest(99, 102, 1) == UINT64_MAX);
    }
    {
        std::vector<int> dense(1100);
        for(int i = 0; i < static_cast<int>(dense.size()); ++i) dense[i] = INT_MIN + (37 * i) % 67;
        StaticRangeKthSmallest<int, 1100> statistics(dense);
        std::sort(dense.begin() + 11, dense.end() - 19);
        for(int index = 11; index < 1081; ++index){
            assert(statistics.kth_smallest(11, 1081, index - 11) == dense[index]);
        }
    }
    {
        std::vector<std::uint32_t> sparse(1100);
        for(std::uint32_t i = 0; i < sparse.size(); ++i) sparse[i] = i * 0x9e3779b9u;
        sparse[7] = UINT32_MAX;
        sparse[23] = UINT32_MAX;
        StaticRangeKthSmallest<std::uint32_t> statistics(sparse);
        std::sort(sparse.begin(), sparse.end());
        for(int index = 0; index < static_cast<int>(sparse.size()); ++index){
            assert(statistics.kth_smallest(0, 1100, index) == sparse[index]);
        }
    }
}

int main(){
    // Dynamic storage: verify growth and retained values.
    {
        StaticRangeKthSmallest<int> tree(std::vector<int>{4, -1, 7, 7, 3});
        assert(tree.kth_smallest(0, 5, 1) == 3); assert(tree.kth_smallest(1, 4, 2) == 7);
    }
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int size, query_count;
    if(!(std::cin >> size >> query_count)){
        self_test();
        return 0;
    }
    std::vector<long long> values(static_cast<std::size_t>(size));
    for(long long& value: values){
        std::cin >> value;
    }
    StaticRangeKthSmallest<long long, 512> statistics(values);
    while(query_count-- != 0){
        int left, right, order;
        std::cin >> left >> right >> order;
        std::cout << statistics.kth_smallest(left, right, order) << '\n';
    }
}
