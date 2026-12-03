// competitive-verifier: STANDALONE

#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <stdexcept>

#include "../../src/algorithm/math/number_theory/modular/tetration_mod.hpp"

namespace{

struct CheckTetrationAtShutdown{
    ~CheckTetrationAtShutdown(){
        if(tetration_mod(2, 3, 998244353) != 16) std::abort();
    }
};

CheckTetrationAtShutdown check_tetration_at_shutdown;

} // namespace

int main(){
    if(tetration_mod(2, 3, 998244353) != 16) return 1;
    try{
        (void)tetration_mod(2, 3, 0);
        return 1;
    }catch(const std::invalid_argument&){
    }
    int query_count;
    if(!(std::cin >> query_count)) return 1;
    while(query_count-- > 0){
        std::uint64_t base, height;
        std::uint32_t modulus;
        std::cin >> base >> height >> modulus;
        std::cout << tetration_mod(base, height, modulus) << '\n';
    }
}
