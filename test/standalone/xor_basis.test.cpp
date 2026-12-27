// competitive-verifier: STANDALONE

#include <cassert>
#include <iostream>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

#include "../../src/structure/bit/xor_basis.hpp"

void test_basic(){
    XorBasis<unsigned, 8> basis;
    assert(basis.empty());
    assert(basis.insert(3));
    assert(basis.insert(5));
    assert(!basis.insert(6));
    assert(basis.rank() == 2);
    assert(basis.contains(0));
    assert(basis.contains(3));
    assert(basis.contains(5));
    assert(basis.contains(6));
    assert(!basis.contains(1));
    assert(basis.maximize() == 6);
    assert(basis.minimize(7) == 1);
    assert(basis.kth_smallest(0) == 0);
    assert(basis.kth_smallest(1) == 3);
    assert(basis.kth_smallest(2) == 5);
    assert(basis.kth_smallest(3) == 6);
    const auto vectors = basis.vectors();
    assert(vectors.size() == static_cast<std::size_t>(basis.rank()));
    XorBasis<unsigned, 8> rebuilt;
    for(const unsigned value: vectors) assert(rebuilt.insert(value));
    for(unsigned value = 0; value < (1U << 8); ++value){
        assert(rebuilt.contains(value) == basis.contains(value));
    }

    XorBasis<unsigned, 8> other;
    other.insert(1);
    basis.merge(other);
    assert(basis.rank() == 3);
    assert(basis.maximize() == 7);

    bool thrown = false;
    try{
        (void)basis.kth_smallest(8);
    }catch(const std::runtime_error&){
        thrown = true;
    }
    assert(thrown);

    thrown = false;
    try{
        (void)basis.insert(1U << 8);
    }catch(const std::runtime_error&){
        thrown = true;
    }
    assert(thrown);

    basis.clear();
    assert(basis.empty());
    assert(basis.vectors().empty());
}

void test_pivots(){
    XorBasis<std::uint64_t> basis;
    assert(basis.kth_smallest(0) == 0);
    for(int i = 0; i < 64; ++i){
        const auto bit = std::uint64_t{1} << i;
        const auto mask = bit | (bit - 1);
        assert(basis.insert(mask));
        assert(basis.kth_smallest(bit) == bit);
        assert(basis.kth_smallest(mask) == mask);
        assert(basis.maximize() == mask);
        assert(basis.minimize(~std::uint64_t{0}) == ~mask);
    }
    basis.clear();
    assert(basis.insert(3));
    assert(basis.insert(9));
    assert(basis.insert(32));
    const std::uint64_t expected[]{0, 3, 9, 10, 32, 35, 41, 42};
    for(unsigned k = 0; k < 8; ++k){
        assert(basis.kth_smallest(k) == expected[k]);
    }
}

int main(){
    test_pivots();
    int query_count;
    if(std::cin >> query_count){
        XorBasis<unsigned long long, 16> basis;
        while(query_count--){
            std::string type;
            unsigned long long value;
            std::cin >> type;
            if(type == "INSERT"){
                std::cin >> value;
                std::cout << basis.insert(value) << '\n';
            }else if(type == "CONTAINS"){
                std::cin >> value;
                std::cout << basis.contains(value) << '\n';
            }else if(type == "MAX"){
                std::cin >> value;
                std::cout << basis.maximize(value) << '\n';
            }else if(type == "MIN"){
                std::cin >> value;
                std::cout << basis.minimize(value) << '\n';
            }else if(type == "KTH"){
                std::cin >> value;
                std::cout << basis.kth_smallest(value) << '\n';
            }else if(type == "RANK"){
                std::cout << basis.rank() << '\n';
            }else if(type == "CLEAR"){
                basis.clear();
            }
        }
        return 0;
    }
    test_basic();
}
