// competitive-verifier: STANDALONE

#include <cassert>
#include <iostream>
#include <stdexcept>

#include "../../src/algorithm/math/number_theory/modular/harmonic_number_mod.hpp"

template<int MOD>
void test_small(){
    Modint<MOD> sum = 0;
    for(int n = 0; n < MOD; ++n){
        if(n) sum += Modint<MOD>(n).inv();
        assert(math::harmonic_number_mod<MOD>(n) == sum);
    }
    for(int n: {-1, MOD}){
        bool thrown = false;
        try{
            (void)math::harmonic_number_mod<MOD>(n);
        }catch(const std::out_of_range&){
            thrown = true;
        }
        assert(thrown);
    }
}

int main(){
    test_small<2>();
    test_small<3>();
    test_small<17>();
    test_small<101>();
    test_small<1427>(); // Odd transform length in the quadratic extension.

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
