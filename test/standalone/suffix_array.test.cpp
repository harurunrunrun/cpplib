// competitive-verifier: STANDALONE

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <limits>
#include <numeric>
#include <random>
#include <string>
#include <vector>
#include "../../src/algorithm/string/suffix/count_distinct_substrings.hpp"
#include "../../src/algorithm/string/suffix/suffix_array.hpp"

std::vector<int> naive_suffix_array(const std::string& s){
    std::vector<int> sa(s.size());
    for(int i = 0; i < static_cast<int>(s.size()); i++) sa[static_cast<std::size_t>(i)] = i;
    std::sort(sa.begin(), sa.end(), [&](int i, int j){
        return s.substr(static_cast<std::size_t>(i)) < s.substr(static_cast<std::size_t>(j));
    });
    return sa;
}

std::vector<int> naive_lcp_array(const std::string& s, const std::vector<int>& sa){
    std::vector<int> lcp;
    for(int i = 0; i + 1 < static_cast<int>(sa.size()); i++){
        int a = sa[static_cast<std::size_t>(i)];
        int b = sa[static_cast<std::size_t>(i + 1)];
        int len = 0;
        while(a + len < static_cast<int>(s.size()) &&
              b + len < static_cast<int>(s.size()) &&
              s[static_cast<std::size_t>(a + len)] == s[static_cast<std::size_t>(b + len)]){
            len++;
        }
        lcp.push_back(len);
    }
    return lcp;
}

std::string random_string(std::mt19937& rng, int n){
    std::string s;
    for(int i = 0; i < n; i++) s.push_back(static_cast<char>('a' + rng() % 5));
    return s;
}

int main(){
    int query_count;
    if(std::cin >> query_count){
        while(query_count--){
            std::string s;
            std::cin >> s;
            if(s == "-") s.clear();
            const auto sa = suffix_array(s);
            const auto lcp = lcp_array(s, sa);
            std::cout << sa.size();
            for(int value: sa) std::cout << ' ' << value;
            std::cout << '\n' << lcp.size();
            for(int value: lcp) std::cout << ' ' << value;
            std::cout << '\n' << count_distinct_substrings(s) << '\n';
        }
        return 0;
    }
    {
        std::string s = "banana";
        std::vector<int> expected_sa = {5, 3, 1, 0, 4, 2};
        std::vector<int> expected_lcp = {1, 3, 0, 0, 2};
        assert(suffix_array(s) == expected_sa);
        assert(lcp_array(s, expected_sa) == expected_lcp);
        assert(lcp_array(s) == expected_lcp);
        assert(count_distinct_substrings(s) == 15);
    }

    {
        std::string bytes;
        for(int repetition = 0; repetition < 3; ++repetition){
            for(int value = 255; value >= 0; --value){
                bytes.push_back(static_cast<char>(value));
            }
        }
        const auto expected = naive_suffix_array(bytes);
        assert(suffix_array(bytes) == expected);
        assert(lcp_array(bytes) == naive_lcp_array(bytes, expected));
    }

    {
        std::string text;
        for(int i = 0; i < 9; ++i) text += "banana";
        const auto expected = naive_suffix_array(text);
        std::vector<short> narrow;
        std::vector<long long> wide;
        std::vector<std::string> tokens;
        for(char c: text){
            narrow.push_back(c == 'a' ? -3 : c == 'b' ? 0 : 5);
            wide.push_back(c == 'a' ? std::numeric_limits<long long>::min()
                : c == 'b' ? 0 : std::numeric_limits<long long>::max());
            tokens.emplace_back(2, c);
        }
        assert(suffix_array(narrow) == expected);
        assert(suffix_array(wide) == expected);
        assert(suffix_array(tokens) == expected);
    }

    {
        std::vector<std::int32_t> integers;
        std::vector<std::uint32_t> unique;
        std::vector<int> reversed;
        constexpr int size = 4193;
        for(int i = 0; i < size; ++i){
            const int symbol = i % 211;
            integers.push_back(static_cast<std::int64_t>(std::numeric_limits<std::int32_t>::min())
                + 20'000'000LL * symbol);
            unique.push_back(std::numeric_limits<std::uint32_t>::max() - 65536U * i);
            reversed.push_back(size - 1 - i);
        }
        integers[210] = std::numeric_limits<std::int32_t>::max();
        std::vector<int> expected(size);
        std::iota(expected.begin(), expected.end(), 0);
        std::sort(expected.begin(), expected.end(), [&](int left, int right){
            return std::lexicographical_compare(integers.begin() + left, integers.end(),
                integers.begin() + right, integers.end());
        });
        assert(suffix_array(integers) == expected);
        assert(suffix_array(unique) == reversed);
    }

    std::mt19937 rng(20260720);
    for(int n = 0; n <= 80; n++){
        for(int step = 0; step < 40; step++){
            std::string s = random_string(rng, n);
            auto expected_sa = naive_suffix_array(s);
            auto expected_lcp = naive_lcp_array(s, expected_sa);
            assert(suffix_array(s) == expected_sa);
            assert(lcp_array(s) == expected_lcp);

            std::vector<int> v;
            for(char c: s) v.push_back(c - 'a');
            assert(suffix_array(v) == expected_sa);
            assert(lcp_array(v) == expected_lcp);
        }
    }
}
