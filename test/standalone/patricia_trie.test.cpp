// competitive-verifier: STANDALONE
#include <cassert>
#include <iostream>
#include <string>
#include <vector>
#include "../../src/structure/trie/string/patricia_trie.hpp"
int main() {
    PatriciaTrie trie;
    for (const char* s : {"", "abc", "abd", "a", "xyz"}) assert(trie.insert(s));
    assert(trie.contains("abc") && !trie.contains("ab"));
    assert(trie.erase("abc") && trie.contains("abd"));

    PatriciaTrie split;
    const std::string prefix(128, 'p');
    const std::string long_key = prefix + std::string(256, 'x');
    const std::string sibling = prefix + std::string(255, 'x') + 'y';
    const std::string binary = prefix + std::string("\0\xff", 2);
    assert(split.insert(long_key));
    assert(split.insert(prefix));
    assert(split.insert(sibling));
    assert(split.insert(binary));
    assert(!split.insert(long_key));
    assert(split.keys() == std::vector<std::string>(
        {prefix, binary, long_key, sibling}
    ));
    assert(split.erase(sibling) && split.erase(binary) && split.erase(prefix));
    assert(split.contains(long_key) && split.size() == 1);
    assert(split.insert(sibling) && split.contains(sibling));
    std::cout << "OK\n";
}
