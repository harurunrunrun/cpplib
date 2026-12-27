// competitive-verifier: STANDALONE
#include <cassert>
#include <iostream>
#include "../../src/structure/string/rope.hpp"
int main() {
    Rope rope("abcdef");
    rope.insert(3, "XYZ");
    rope.erase(1, 2);
    rope.set(0, 'Q');
    assert(rope.str() == "QXYZdef" && rope.substr(1, 3) == "XYZ");
    for (std::size_t i = 0; i <= rope.size(); ++i) {
        rope.insert(i, "!");
        assert(rope.at(i) == '!');
        rope.erase(i, 1);
        for (std::size_t j = i; j <= rope.size(); ++j) {
            assert(rope.substr(i, j - i) == std::string("QXYZdef").substr(i, j - i));
        }
    }
    rope.erase(0, rope.size());
    rope.insert(0, "");
    rope.erase(0, 0);
    assert(rope.empty() && rope.substr(0, 0).empty());
    rope.insert(0, "a");
    rope.erase(0, 1);
    assert(rope.empty());
    try {
        (void)rope.substr(1, 0);
        assert(false);
    } catch (const std::out_of_range&) {}
    std::cout << "OK\n";
}
