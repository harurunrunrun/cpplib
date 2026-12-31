// competitive-verifier: STANDALONE

#include <cassert>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

#include "../../src/algorithm/string/sequence/whole_string_repetition_count.hpp"

int main(){
    assert(whole_string_repetition_count(std::string()) == 0);
    assert(whole_string_repetition_count(std::string("a")) == 1);
    assert(whole_string_repetition_count(std::string("ababab")) == 3);
    assert(whole_string_repetition_count(std::string("ababa")) == 1);
    assert(whole_string_repetition_count(std::vector<int>{1, 2, 1, 2}) == 2);

    // A factor may fail before another succeeds, or after a partial reduction.
    assert(whole_string_repetition_count(std::string_view("ababab")) == 3);
    assert(whole_string_repetition_count(std::string("abcabcabcabc")) == 4);
    assert(whole_string_repetition_count(std::string("ababaababa")) == 2);
    assert(whole_string_repetition_count(std::string("a\0ba\0b", 6)) == 2);
    assert(whole_string_repetition_count(std::vector<int>{1, 2, 1, 2, 1, 2, 1, 2}) == 4);
    std::string repeated;
    for(int i = 0; i < 35; ++i) repeated += "aabbcc";
    assert(whole_string_repetition_count(repeated) == 35);
    repeated.back() = 'd';
    assert(whole_string_repetition_count(repeated) == 1);

    std::string text;
    while(std::cin >> text && text != "*"){
        std::cout << whole_string_repetition_count(text) << '\n';
    }
}
