// competitive-verifier: STANDALONE

#include <cassert>
#include <iostream>
#include <stdexcept>
#include <vector>

#include "../../src/algorithm/math/number_theory/modular/harmonic_number_mod.hpp"

template<int MOD>
void test_small(){
    Modint<MOD> sum = 0;
    for(int n = 0; n < MOD; ++n){
        if(n) sum += Modint<MOD>(n).inv();
        assert(math::harmonic_number_mod<MOD>(n) == sum);
    }
    assert(math::harmonic_numbers_mod<MOD>({}).empty());
    const auto batch = math::harmonic_numbers_mod<MOD>({MOD - 1, 1, 0, 1});
    assert(batch[0] == sum && batch[1] == 1 && batch[2] == 0 && batch[3] == 1);
    for(int n: {-1, MOD}){
        bool thrown = false;
        try{
            (void)math::harmonic_number_mod<MOD>(n);
        }catch(const std::out_of_range&){
            thrown = true;
        }
        assert(thrown);
        thrown = false;
        try{
            (void)math::harmonic_numbers_mod<MOD>({0, n});
        }catch(const std::out_of_range&){
            thrown = true;
        }
        assert(thrown);
    }
}

template<int P>
void test_repeated_and_batch(){
    using Mint = Modint<P>;
    std::vector<Mint> sums(60001);
    for(int i = 1; i <= 60000; ++i) sums[i] = sums[i - 1] + Mint(i).inv();

    // Repeated queries in one small interval exercise both levels of tables.
    for(int i = 0; i <= 60000; ++i){
        assert(math::harmonic_number_mod<P>(i) == sums[i]);
    }
    for(int count: {1, 2048, 10000}){
        std::vector<long long> queries;
        std::vector<Mint> expected;
        for(int i = 0; i < count; ++i){
            const int n = 349 + (i * 7919) % 59000;
            queries.push_back(i % 2 ? P - 1 - n : n);
            expected.push_back(sums[n]);
        }
        assert(math::harmonic_numbers_mod<P>(queries) == expected);
    }
}

int main(){
    test_small<2>();
    test_small<3>();
    test_small<17>();
    test_small<101>();
    test_small<1427>(); // Odd transform length in the quadratic extension.

    test_repeated_and_batch<998244353>();
    test_repeated_and_batch<1000000007>();

    int q;
    if(!(std::cin >> q)) return 0;
    while(q--){
        int p, n;
        std::cin >> p >> n;
        switch(p){
            case 65521: std::cout << math::harmonic_number_mod<65521>(n); break;
            case 65537: std::cout << math::harmonic_number_mod<65537>(n); break;
            case 998244353: std::cout << math::harmonic_number_mod<998244353>(n); break;
            case 1000000007: std::cout << math::harmonic_number_mod<1000000007>(n); break;
            case 2047813147: std::cout << math::harmonic_number_mod<2047813147>(n); break;
            case 2147483647: std::cout << math::harmonic_number_mod<2147483647>(n); break;
            default: return 1;
        }
        std::cout << '\n';
    }
}
