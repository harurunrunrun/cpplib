// competitive-verifier: STANDALONE

#define main onlinejudge_adapter_main
#include "../onlinejudge/bat3.longest_decreasing_subsequence_with_pivot_reset.test.cpp"
#undef main

#include <cassert>
#include <limits>
#include <stdexcept>

int main(){
    assert(longest_decreasing_subsequence_with_pivot_reset(
        std::vector<int>{5, 4, 100, 3}, 1
    ) == 4);

    assert(longest_decreasing_subsequence_with_pivot_reset({2, 2, 2, 2}, 1) == 2);
    assert(longest_decreasing_subsequence_with_pivot_reset({5, 4, 3, 9, 2, 1}, 3) == 5);
    assert(longest_decreasing_subsequence_with_pivot_reset({1, 4, 3, 2}, 0) == 4);
    assert(longest_decreasing_subsequence_with_pivot_reset({1, 4, 3, 2}, 3) == 3);
    assert(longest_decreasing_subsequence_with_pivot_reset(
        {std::numeric_limits<int>::lowest(), std::numeric_limits<int>::max(), 0}, 0
    ) == 3);

    bool invalid_pivot_rejected = false;
    try{
        (void)longest_decreasing_subsequence_with_pivot_reset({1}, -1);
    }catch(const std::runtime_error&){
        invalid_pivot_rejected = true;
    }
    assert(invalid_pivot_rejected);
    return onlinejudge_adapter_main();
}
