#ifndef CPPLIB_SRC_ALGORITHM_MATH_LINEAR_ALGEBRA_GF2_INTERSECTION_OF_F2_VECTOR_SPACES_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_LINEAR_ALGEBRA_GF2_INTERSECTION_OF_F2_VECTOR_SPACES_HPP_INCLUDED

#include <array>
#include <bit>
#include <concepts>
#include <limits>
#include <type_traits>
#include <vector>

template<std::unsigned_integral UInt>
std::vector<UInt> intersection_of_f2_vector_spaces(
    const std::vector<UInt>& first,
    const std::vector<UInt>& second
){
    using Word = std::make_unsigned_t<std::conditional_t<std::is_same_v<UInt, bool>, unsigned char, UInt>>;
    using Rows = std::array<Word, std::numeric_limits<UInt>::digits>;
    struct Basis{
        Rows rows{};
        Word pivots = 0;
        Word support = 0;

        void insert(Word value){
            while(value != 0){
                const int pivot = std::bit_width(value) - 1;
                if(rows[pivot] != 0){
                    value ^= rows[pivot];
                }else{
                    rows[pivot] = value;
                    pivots |= static_cast<Word>(Word{1} << pivot);
                    return;
                }
            }
        }

        Word reduce(Word value) const{
            for(Word remaining = value & pivots; remaining != 0; remaining = value & pivots){
                value ^= rows[std::bit_width(remaining) - 1];
            }
            return value;
        }

        std::vector<UInt> reduced_vectors(){
            const bool coordinate_space = pivots == support;
            if(!coordinate_space){
                for(Word pending = pivots; pending != 0;){
                    const int pivot = std::countr_zero(pending);
                    pending &= pending - 1;
                    const Word bit = static_cast<Word>(Word{1} << pivot);
                    for(Word higher = pending; higher != 0; higher &= higher - 1){
                        auto& row = rows[std::countr_zero(higher)];
                        if((row & bit) != 0) row ^= rows[pivot];
                    }
                }
            }
            std::vector<UInt> result;
            result.reserve(std::popcount(pivots));
            for(Word pending = pivots; pending != 0;){
                const int pivot = std::bit_width(pending) - 1;
                const Word bit = static_cast<Word>(Word{1} << pivot);
                result.push_back(static_cast<UInt>(coordinate_space ? bit : rows[pivot]));
                pending ^= bit;
            }
            return result;
        }
    };
    const auto make_basis = [](const std::vector<UInt>& vectors){
        Basis basis;
        for(UInt vector: vectors){
            basis.support |= static_cast<Word>(vector);
            if(basis.support == static_cast<Word>(std::numeric_limits<UInt>::max())) break;
        }
        for(UInt vector: vectors){
            if(basis.pivots == basis.support) break;
            basis.insert(static_cast<Word>(vector));
        }
        return basis;
    };

    auto first_basis = make_basis(first);
    if(first_basis.pivots == 0) return {};
    auto second_basis = make_basis(second);
    if(second_basis.pivots == 0) return {};
    if(first_basis.pivots == first_basis.support && (second_basis.support & ~first_basis.support) == 0){
        return second_basis.reduced_vectors();
    }
    if(second_basis.pivots == second_basis.support && (first_basis.support & ~second_basis.support) == 0){
        return first_basis.reduced_vectors();
    }

    Rows quotient{}, quotient_first_part{};
    Basis intersection;
    for(Word pending = second_basis.pivots; pending != 0;){
        const int pivot = std::bit_width(pending) - 1;
        pending ^= static_cast<Word>(Word{1} << pivot);
        const Word vector = second_basis.rows[pivot];
        Word residual = first_basis.reduce(vector);
        Word first_part = vector ^ residual;
        while(residual != 0){
            const int bit = std::bit_width(residual) - 1;
            if(quotient[bit] == 0){
                quotient[bit] = residual;
                quotient_first_part[bit] = first_part;
                break;
            }
            residual ^= quotient[bit];
            first_part ^= quotient_first_part[bit];
        }
        if(residual == 0) intersection.insert(first_part);
    }
    return intersection.reduced_vectors();
}

#endif  // CPPLIB_SRC_ALGORITHM_MATH_LINEAR_ALGEBRA_GF2_INTERSECTION_OF_F2_VECTOR_SPACES_HPP_INCLUDED
