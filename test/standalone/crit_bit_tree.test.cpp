// competitive-verifier: STANDALONE
#include <cassert>
#include <iostream>
#include <string>
#include <vector>
#include "../../src/structure/trie/string/crit_bit_tree.hpp"
int main() {
    CritBitTree trie;
    for (const char* s : {"", "abc", "abd", "a", "xyz"}) assert(trie.insert(s));
    assert(trie.contains("abc") && !trie.contains("ab"));
    assert(trie.erase("abc") && trie.contains("abd"));

    for (int length : {31, 32, 33, 63, 64, 65}) {
        CritBitTree split;
        const std::string prefix(length, 'a');
        for (unsigned bit = 1; bit <= 128; bit <<= 1) {
            assert(split.insert(prefix + static_cast<char>(bit)));
        }
        assert(split.insert(prefix) && !split.insert(prefix));
        assert(split.keys().front() == prefix);
        for (unsigned bit = 1; bit <= 128; bit <<= 1) {
            const auto word = prefix + static_cast<char>(bit);
            assert(split.contains(word) && split.erase(word));
        }
        assert(split.size() == 1 && split.contains(prefix));
    }
    std::cout << "OK\n";
}
