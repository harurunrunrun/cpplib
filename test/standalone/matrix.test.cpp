// competitive-verifier: STANDALONE

#define PROBLEM "https://example.com/standalone/matrix"

#include <cassert>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>
#include "../../src/structure/matrix/matrix.hpp"
#include "../../src/structure/matrix/modint_product.hpp"
#include "../../src/structure/modint/modint.hpp"


template<class T, int N>
Matrix<T, N, N> identity_matrix(int n){
    Matrix<T, N, N> res(n, n);
    for(int i = 0; i < n; i++){
        res(i, i) = T(1);
    }
    return res;
}

template<class T, int N>
Matrix<T, N, N> matrix_pow(Matrix<T, N, N> base, long long exponent){
    Matrix<T, N, N> res = identity_matrix<T, N>(base.rows());
    while(exponent > 0){
        if(exponent & 1) res = res * base;
        base = base * base;
        exponent >>= 1;
    }
    return res;
}

int main(){
    {
        using mint = Modint<2147483647>;
        Matrix<mint, 12, 12> a(9, 9);
        Matrix<mint, -1, 4> column(9, 1);
        for(int i = 0; i < 9; ++i){
            column(i, 0) = mint(-1);
            for(int j = 0; j < 9; ++j) a(i, j) = mint(i == j ? -1 - i : -1);
        }
        const auto product = a * column;
        for(int i = 0; i < 9; ++i) assert(product(i, 0) == mint(9 + i));
        for(long long m: {0LL, 1LL, 2LL, 17LL, 18LL, 19LL, 1000000000000000007LL}){
            const auto expected = matrix_pow(a, m);
            assert(a.pow_entry_bmbm(m, 0, 8) == expected(0, 8));
            assert(a.pow_entry_bmbm(m, 80) == expected(8, 8));
        }
    }
    {
        using mint = Modint<2147483647>;
        Matrix<mint, 24, 48> left(17, 41);
        Matrix<mint, -1, 21> right(41, 17);
        for(int i = 0; i < left.rows(); ++i){
            for(int j = 0; j < left.cols(); ++j) left(i, j) = mint(-1);
        }
        for(int i = 0; i < right.rows(); ++i){
            for(int j = 1; j < right.cols(); ++j) right(i, j) = mint(-1);
        }
        const auto product = left * right;
        for(int i = 0; i < product.rows(); ++i){
            for(int j = 0; j < product.cols(); ++j) assert(product(i, j) == mint(j == 0 ? 0 : 41));
        }
    }
    {
        Matrix<bool> matrix(std::vector<std::vector<bool>>{{true, false}, {false, true}});
        static_assert(std::is_same_v<decltype(matrix(0, 0)), bool&>);
        const auto& view = matrix;
        static_assert(std::is_same_v<decltype(view(0, 0)), const bool&>);
        matrix(0, 1) = true;
        const auto square = matrix * matrix;
        assert(square(0, 0) && square(0, 1) && !square(1, 0) && square(1, 1));
        assert(matrix.transposed()(1, 0));
        Matrix<bool, 2, 2> fixed(std::vector<std::vector<bool>>{{true, false}, {false, true}});
        assert((fixed * matrix)(0, 1) && (matrix * fixed)(0, 1));
    }

    {using mint = Modint998244353; Matrix<mint> a(std::vector<std::vector<mint>>{{1,1},{1,0}}); auto b=a*a; assert(b(0,0)==mint(2)); assert(a.pow_entry_bmbm(20,0,1)==mint(6765)); Matrix<mint,3,4> f(std::vector<std::vector<mint>>{{1,1},{1,0}}); assert((f*a)(0,0)==mint(2)); assert((a*f)(0,0)==mint(2)); assert(a.transposed()==a); Matrix<mint> z(0,7); assert(z.rows()==0 && z.cols()==7);}

    int q;
    if(std::cin >> q){
        using input_mint = Modint998244353;
        while(q--){
            std::string operation;
            std::cin >> operation;
            if(operation == "BMBM"){
                int n, row, col;
                long long exponent;
                std::cin >> n >> exponent >> row >> col;
                Matrix<input_mint, 8, 8> matrix(n, n);
                for(int i = 0; i < n; i++){
                    for(int j = 0; j < n; j++) std::cin >> matrix(i, j);
                }
                std::cout << matrix.pow_entry_bmbm(exponent, row, col) << '\n';
            }else{
                int rows, inner, cols;
                std::cin >> rows >> inner >> cols;
                auto lhs = std::make_unique<Matrix<input_mint, 1024, 1024>>(rows, inner);
                auto rhs = std::make_unique<Matrix<input_mint, 1024, 1024>>(inner, cols);
                for(int i = 0; i < rows; i++){
                    for(int j = 0; j < inner; j++) std::cin >> (*lhs)(i, j);
                }
                for(int i = 0; i < inner; i++){
                    for(int j = 0; j < cols; j++) std::cin >> (*rhs)(i, j);
                }
                const auto product = *lhs * *rhs;
                std::cout << rows << ' ' << cols;
                for(int i = 0; i < rows; i++){
                    for(int j = 0; j < cols; j++){
                        std::cout << ' ' << product(i, j).val();
                    }
                }
                std::cout << '\n';
            }
        }
        return 0;
    }

    Matrix<long long, 3, 4> empty;
    assert(empty.rows() == 0);
    assert(empty.cols() == 0);
    assert(empty.empty());
    assert((Matrix<long long, 3, 4>::zero(0, 3).empty()));

    Matrix<long long, 3, 4> a(2, 3);
    assert(a.rows() == 2);
    assert(a.cols() == 3);
    assert(!a.empty());

    long long value = 1;
    for(int i = 0; i < a.rows(); i++){
        for(int j = 0; j < a.cols(); j++){
            a(i, j) = value++;
        }
    }

    Matrix<long long, 3, 4> b({{6, 5, 4}, {3, 2, 1}});
    Matrix<long long, 3, 4> sum = a + b;
    assert(sum(0, 0) == 7);
    assert(sum(0, 1) == 7);
    assert(sum(1, 2) == 7);

    Matrix<long long, 3, 4> diff = sum - b;
    assert(diff == a);
    assert(diff != b);

    Matrix<long long, 3, 4> compound = a;
    compound += b;
    assert(compound == sum);
    compound -= b;
    assert(compound == a);
    compound *= 6;
    compound /= 3;
    assert(compound == a * 2);
    assert(+a == a);

    Matrix<long long, 3, 4> neg = -a;
    for(int i = 0; i < a.rows(); i++){
        for(int j = 0; j < a.cols(); j++){
            assert(neg(i, j) == -a(i, j));
        }
    }

    Matrix<long long, 3, 4> scaled = a * 3;
    scaled /= 3;
    assert(scaled == a);
    assert(3 * a == a * 3);
    assert((a * 6) / 3 == a * 2);

    Matrix<long long, 3, 2> c({{1, 2}, {3, 4}, {5, 6}});
    Matrix<long long, 3, 2> prod = a * c;
    assert(prod.rows() == 2);
    assert(prod.cols() == 2);
    assert(prod(0, 0) == 22);
    assert(prod(0, 1) == 28);
    assert(prod(1, 0) == 49);
    assert(prod(1, 1) == 64);

    auto tr = a.transposed();
    assert(tr.rows() == 3);
    assert(tr.cols() == 2);
    for(int i = 0; i < a.rows(); i++){
        for(int j = 0; j < a.cols(); j++){
            assert(tr(j, i) == a(i, j));
        }
    }
    const Matrix<long long, 3, 4>& const_a = a;
    assert(const_a(1, 2) == 6);

    using mint = Modint998244353;
    Matrix<mint, 4, 4> fib({{1, 1}, {1, 0}});
    Matrix<mint, 4, 4> fib_10 = matrix_pow(fib, 10);
    assert(fib.pow_entry_bmbm(10, 0, 0) == fib_10(0, 0));
    assert(fib.pow_entry_bmbm(10, 1) == fib_10(0, 1));

    long long big_exponent = 1000000000000LL;
    Matrix<mint, 4, 4> fib_big = matrix_pow(fib, big_exponent);
    assert(fib.pow_entry_bmbm(big_exponent, 0, 0) == fib_big(0, 0));
    assert(fib.pow_entry_bmbm(big_exponent, 1, 1) == fib_big(1, 1));

    Matrix<mint, 4, 4> d({{2, 3, 5}, {7, 11, 13}, {17, 19, 23}});
    for(long long exponent = 0; exponent <= 40; exponent++){
        Matrix<mint, 4, 4> expected = matrix_pow(d, exponent);
        for(int i = 0; i < d.rows(); i++){
            for(int j = 0; j < d.cols(); j++){
                assert(d.pow_entry_bmbm(exponent, i, j) == expected(i, j));
                assert(d.pow_entry_bmbm(exponent, i * d.cols() + j) == expected(i, j));
            }
        }
    }

    Matrix<mint, 3, 3> zero(2, 2);
    assert(zero.pow_entry_bmbm(0, 0, 0) == mint(1));
    assert(zero.pow_entry_bmbm(100, 0, 0) == mint(0));
    assert(zero.pow_entry_bmbm(100, 0, 1) == mint(0));

    bool thrown = false;
    try{
        Matrix<int, 2, 2> bad(3, 1);
    }catch(const std::runtime_error&){
        thrown = true;
    }
    assert(thrown);

    thrown = false;
    try{
        Matrix<int, 2, 2> bad({{1}, {2, 3}});
    }catch(const std::runtime_error&){
        thrown = true;
    }
    assert(thrown);

    thrown = false;
    try{
        (void)a(-1, 0);
    }catch(const std::runtime_error&){
        thrown = true;
    }
    assert(thrown);

    thrown = false;
    try{
        Matrix<long long, 3, 4> wrong_shape(1, 3);
        (void)(a + wrong_shape);
    }catch(const std::runtime_error&){
        thrown = true;
    }
    assert(thrown);

    thrown = false;
    try{
        Matrix<long long, 3, 2> wrong_inner(2, 2);
        (void)(a * wrong_inner);
    }catch(const std::runtime_error&){
        thrown = true;
    }
    assert(thrown);

    thrown = false;
    try{
        fib.pow_entry_bmbm(-1, 0, 0);
    }catch(const std::runtime_error&){
        thrown = true;
    }
    assert(thrown);

    thrown = false;
    try{
        Matrix<mint, 3, 4> nonsquare(2, 3);
        nonsquare.pow_entry_bmbm(5, 0, 0);
    }catch(const std::runtime_error&){
        thrown = true;
    }
    assert(thrown);

    thrown = false;
    try{
        fib.pow_entry_bmbm(5, 4);
    }catch(const std::runtime_error&){
        thrown = true;
    }
    assert(thrown);

    thrown = false;
    try{
        fib.pow_entry_bmbm(5, -1, 0);
    }catch(const std::runtime_error&){
        thrown = true;
    }
    assert(thrown);
}
