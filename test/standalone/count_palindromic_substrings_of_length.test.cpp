// competitive-verifier: STANDALONE

#include <cassert>
#include <iostream>
#include <string>

#include "../../src/algorithm/string/palindrome/count_palindromic_substrings_of_length.hpp"

int main(){
    assert(count_palindromic_substrings_of_length("", 1) == 0);
    assert(count_palindromic_substrings_of_length("a", 1) == 1);
    assert(count_palindromic_substrings_of_length("aaaa", 2) == 3);
    assert(count_palindromic_substrings_of_length("ababa", 3) == 3);
    assert(count_palindromic_substrings_of_length("abc", 0) == 0);
    assert(count_palindromic_substrings_of_length("abc", 4) == 0);

    assert(count_palindromic_substrings_of_length("abccba", 4) == 1);
    assert(count_palindromic_substrings_of_length("abcda", 5) == 0);
    assert(count_palindromic_substrings_of_length(std::string("a\0a", 3), 3) == 1);
    assert(count_palindromic_substrings_of_length("xabccbayz", 6) == 1);
    assert(count_palindromic_substrings_of_length("xxabccbayz", 6) == 1);
    assert(count_palindromic_substrings_of_length("abababababab", 6) == 0);
    assert(count_palindromic_substrings_of_length("abababababab", 7) == 6);
    assert(count_palindromic_substrings_of_length("aaaaaaaaaaaa", 6) == 7);
    assert(count_palindromic_substrings_of_length("abababababac", 7) == 5);

    int test_count;
    if(!(std::cin >> test_count)) return 0;
    while(test_count-- > 0){
        int length;
        std::string text;
        std::cin >> length >> text;
        std::cout << count_palindromic_substrings_of_length(text, length) << '\n';
    }
}
