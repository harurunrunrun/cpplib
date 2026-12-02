// competitive-verifier: STANDALONE

#include <cassert>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "../../src/algorithm/fft/transform/convolution.hpp"
#include "../../src/algorithm/fft/transform/large_convolution_ntt.hpp"
#include "../../src/algorithm/fft/transform/montgomery_ntt.hpp"
#include "../../src/algorithm/fft/transform/multiplicative_convolution_power.hpp"

template<int MOD>
std::vector<Modint<MOD>> naive_convolution(const std::vector<Modint<MOD>>& a, const std::vector<Modint<MOD>>& b){
    if(a.empty() || b.empty()){
        return {};
    }
    std::vector<Modint<MOD>> res(a.size() + b.size() - 1);
    for(std::size_t i = 0; i < a.size(); i++){
        for(std::size_t j = 0; j < b.size(); j++){
            res[i + j] += a[i] * b[j];
        }
    }
    return res;
}

template<int MOD>
void assert_equal(const std::vector<Modint<MOD>>& a, const std::vector<Modint<MOD>>& b){
    assert(a.size() == b.size());
    for(std::size_t i = 0; i < a.size(); i++){
        assert(a[i] == b[i]);
    }
}

void test_fast_and_multiplicative(){
    using mint = Modint998244353;
    std::vector<mint> a(70), b(67);
    for(std::size_t i = 0; i < a.size(); ++i) a[i] = static_cast<long long>(i * i) - 9;
    for(std::size_t i = 0; i < b.size(); ++i) b[i] = static_cast<long long>(i) * 7 - 31;
    assert_equal(fast_convolution_ntt(a, b), naive_convolution(a, b));
    assert(fast_convolution_ntt(std::vector<mint>{}, a).empty());
    for(int n: {5, 8}){
        std::vector<mint> weights(n);
        for(int i = 0; i < n; ++i) weights[i] = i - 2;
        std::vector<mint> expected(n);
        expected[1] = 1;
        for(int length = 0; length <= 7; ++length){
            const auto actual = n == 5 ? prime_multiplicative_power(weights, length)
                                       : power_two_multiplicative_power(weights, length);
            assert_equal(actual, expected);
            std::vector<mint> next(n);
            for(int i = 0; i < n; ++i)
                for(int j = 0; j < n; ++j) next[i * j % n] += expected[i] * weights[j];
            expected.swap(next);
        }
    }
    assert_equal(power_two_multiplicative_power(std::vector<mint>{7}, 3), std::vector<mint>{343});
    const std::uint64_t exponent = UINT64_MAX;
    const std::vector<mint> unit{0, 37};
    assert_equal(prime_multiplicative_power(unit, exponent),
                 std::vector<mint>{0, mint(37).pow(exponent % (998244353 - 1))});
}

void test_large_convolution(){
    using mint = Modint998244353;
    const auto check = [](int n, int m, std::size_t limit){
        std::vector<mint> a(n), b(m);
        for(int i = 0; i < n; ++i) a[i] = i * i - 8 * i - 163;
        for(int i = 0; i < m; ++i) b[i] = 117 - i * i * i;
        const auto expected = naive_convolution(a, b);
        assert_equal(large_convolution_ntt(a, b, limit), expected);
        assert_equal(large_convolution_ntt(b, a, limit), expected);
        assert_equal(large_convolution_ntt(a, a, limit), naive_convolution(a, a));
    };
    check(3, 450, 128);
    check(43, 251, 128);
    check(43, 186, 128);
    check(71, 74, 128);
    check(128, 129, 64);
    check(223, 251, 128);
    check(503, 137, 128);
}

void test_ntt(){
    using mint = Modint<998244353>;
    std::vector<mint> a = {1, 2, 3, 4, 5};
    std::vector<mint> b = {6, 7, 8};
    assert_equal(convolution_ntt(a, b), naive_convolution(a, b));

    for(int n = 1; n <= 16; n++){
        for(int m = 1; m <= 16; m++){
            a.assign(n, 0);
            b.assign(m, 0);
            for(int i = 0; i < n; i++){
                a[i] = i * i - 3 * i + 7;
            }
            for(int i = 0; i < m; i++){
                b[i] = i * 5 - 4;
            }
            assert_equal(convolution_ntt(a, b), naive_convolution(a, b));
        }
    }
    for(int n: {32, 33}){
        a.assign(n, 998244352);
        b.assign(65, 998244351);
        assert_equal(convolution_ntt(a, b), naive_convolution(a, b));
        assert_equal(fast_convolution_ntt(a, b), naive_convolution(a, b));
    }
}

void test_arbitrary_mod(){
    using mint = Modint<1000000007>;
    for(int n = 1; n <= 18; n++){
        for(int m = 1; m <= 18; m++){
            std::vector<mint> a(n), b(m);
            for(int i = 0; i < n; i++){
                a[i] = (long long)i * i * i - 9 * i + 11;
            }
            for(int i = 0; i < m; i++){
                b[i] = (long long)i * i - 8 * i - 5;
            }
            assert_equal(arbitrary_mod_convolution(a, b), naive_convolution(a, b));
        }
    }
    for(int n: {32, 33}){
        const std::vector<mint> a(n, 1000000006), b(65, 1000000005);
        assert_equal(arbitrary_mod_convolution(a, b), naive_convolution(a, b));
    }
}

void test_empty(){
    using mint = Modint<998244353>;
    assert(convolution_ntt(std::vector<mint>{}, std::vector<mint>{1}).empty());
    assert(arbitrary_mod_convolution(std::vector<Modint<1000000007>>{}, std::vector<Modint<1000000007>>{1}).empty());
}

void test_transform(){
    using mint = Modint<998244353>;
    std::vector<mint> a = {1, 2, 3, 4, 5, 6, 7, 8};
    auto b = a;
    number_theoretic_transform(b);
    number_theoretic_transform(b, true);
    assert_equal(a, b);

    using small_mint = Modint<97>;
    for(int n: {1, 2, 4, 8, 16, 32}){
        std::vector<small_mint> sequence(n), expected(n);
        for(int i = 0; i < n; ++i) sequence[i] = 7 * i * i + 3 * i - 4;
        const auto root = small_mint(convolution_internal::primitive_root<97>()).pow(96 / n);
        for(int i = 0; i < n; ++i){
            for(int j = 0; j < n; ++j){
                expected[i] += sequence[j] * root.pow(i * j);
            }
        }
        auto transformed = sequence;
        number_theoretic_transform(transformed);
        assert_equal(transformed, expected);
        number_theoretic_transform(transformed, true);
        assert_equal(transformed, sequence);
    }
}

void test_exceptions(){
    using mint = Modint<998244353>;
    bool thrown = false;
    try{
        std::vector<mint> a = {1, 2, 3};
        number_theoretic_transform(a);
    }catch(const std::runtime_error&){
        thrown = true;
    }
    assert(thrown);
    thrown = false;
    try{
        convolution_ntt(std::vector<Modint<17>>(1, 1), std::vector<Modint<17>>(17, 1));
    }catch(const std::runtime_error&){
        thrown = true;
    }
    assert(thrown);
}

int main(){
    test_fast_and_multiplicative();
    test_large_convolution();
    int q;
    if(std::cin >> q){
        while(q--){
            std::string type;
            int n, m;
            std::cin >> type >> n >> m;
            if(type == "NTT"){
                using mint = Modint<998244353>;
                std::vector<mint> a(static_cast<std::size_t>(n));
                std::vector<mint> b(static_cast<std::size_t>(m));
                for(auto& value: a) std::cin >> value;
                for(auto& value: b) std::cin >> value;
                const auto result = convolution_ntt(a, b);
                std::cout << result.size();
                for(const auto& value: result) std::cout << ' ' << value;
                std::cout << '\n';
            }else{
                using mint = Modint<1000000007>;
                std::vector<mint> a(static_cast<std::size_t>(n));
                std::vector<mint> b(static_cast<std::size_t>(m));
                for(auto& value: a) std::cin >> value;
                for(auto& value: b) std::cin >> value;
                const auto result = arbitrary_mod_convolution(a, b);
                std::cout << result.size();
                for(const auto& value: result) std::cout << ' ' << value;
                std::cout << '\n';
            }
        }
        return 0;
    }

    test_ntt();
    test_arbitrary_mod();
    test_empty();
    test_transform();
    test_exceptions();
}
