// competitive-verifier: STANDALONE

#include <bitset>
#include <cassert>
#include <cstddef>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#include "../../src/algorithm/math/linear_algebra/gf2/matrix_product_mod_2.hpp"
#include "../../src/algorithm/math/linear_algebra/gf2/matrix_product_mod_2.hpp"

void check_dense_product(){
    constexpr std::size_t rows = 144, inner = 137, columns = 161, capacity = 192;
    std::mt19937 rng(144097);
    std::vector<std::bitset<capacity>> left(rows), right(inner);
    std::vector<std::vector<bool>> dynamic_left(rows, std::vector<bool>(inner));
    std::vector<std::vector<bool>> dynamic_right(inner, std::vector<bool>(columns));
    for(std::size_t i = 0; i < rows; ++i){
        for(std::size_t j = 0; j < inner; ++j){
            left[i][j] = dynamic_left[i][j] = (rng() & 1) != 0;
        }
        left[i].set(capacity - 1);
    }
    for(std::size_t i = 0; i < inner; ++i){
        for(std::size_t j = 0; j < columns; ++j){
            right[i][j] = dynamic_right[i][j] = (rng() & 1) != 0;
        }
        right[i].set(capacity - 1);
    }
    const auto fixed = matrix_product_mod_2(left, right, inner, columns);
    const auto dynamic = matrix_product_mod_2(dynamic_left, dynamic_right);
    for(std::size_t i = 0; i < rows; ++i){
        for(std::size_t j = 0; j < columns; ++j){
            bool expected = false;
            for(std::size_t k = 0; k < inner; ++k){
                expected ^= dynamic_left[i][k] && dynamic_right[k][j];
            }
            assert(fixed[i][j] == expected && dynamic[i][j] == expected);
        }
        for(std::size_t j = columns; j < capacity; ++j) assert(!fixed[i][j]);
    }
}

int main(){
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    check_dense_product();

    std::size_t rows;
    std::size_t inner_size;
    std::size_t columns;
    std::cin >> rows >> inner_size >> columns;
    constexpr std::size_t capacity = 4096;
    std::vector<std::bitset<capacity>> lhs(rows);
    std::vector<std::bitset<capacity>> rhs(inner_size);
    std::string line;
    for(std::size_t row = 0; row < rows; ++row){
        std::cin >> line;
        for(std::size_t column = 0; column < inner_size; ++column){
            lhs[row].set(column, line[column] == '1');
        }
    }
    for(std::size_t row = 0; row < inner_size; ++row){
        std::cin >> line;
        for(std::size_t column = 0; column < columns; ++column){
            rhs[row].set(column, line[column] == '1');
        }
    }

    const auto result = matrix_product_mod_2<capacity, capacity>(
        lhs, rhs, inner_size, columns
    );
    for(const auto& row: result){
        for(std::size_t column = 0; column < columns; ++column){
            std::cout << static_cast<int>(row.test(column));
        }
        std::cout << '\n';
    }
}
