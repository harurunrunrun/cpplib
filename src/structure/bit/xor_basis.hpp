#ifndef CPPLIB_SRC_STRUCTURE_BIT_XOR_BASIS_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_BIT_XOR_BASIS_HPP_INCLUDED

#include <array>
#include <bit>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <vector>

template<
    class UInt,
    int BITS = std::numeric_limits<UInt>::digits
>
struct XorBasis{
    static_assert(std::is_unsigned_v<UInt>);
    static_assert(0 < BITS);
    static_assert(BITS <= std::numeric_limits<UInt>::digits);

private:
    using Mask = std::make_unsigned_t<std::conditional_t<std::is_same_v<UInt, bool>, unsigned char, UInt>>;
    std::array<UInt, static_cast<std::size_t>(BITS)> basis{};
    Mask pivots = 0;

    static void check_value(UInt value, const char* message){
        if constexpr(BITS < std::numeric_limits<UInt>::digits){
            if((value >> BITS) != 0)[[unlikely]]{
                throw std::runtime_error(message);
            }
        }
    }

    UInt reduce(UInt value) const{
        // The reduced rows have no other pivot bits, so these indices stay valid.
        for(Mask pending = value & pivots; pending != 0; pending &= pending - 1){
            value ^= basis[std::countr_zero(pending)];
        }
        return value;
    }

public:
    XorBasis() = default;

    void clear(){
        basis.fill(UInt(0));
        pivots = 0;
    }

    int rank() const{
        return std::popcount(pivots);
    }

    bool empty() const{
        return pivots == 0;
    }

    bool insert(UInt value){
        check_value(value, "library assertion fault: range violation (XorBasis::insert).");
        value = reduce(value);
        if(value == 0) return false;

        const int pivot = std::bit_width(static_cast<Mask>(value)) - 1;
        const Mask pivot_bit = Mask(1) << pivot;
        for(Mask higher = pivots & ~(pivot_bit - 1); higher != 0; higher &= higher - 1){
            auto& row = basis[std::countr_zero(higher)];
            if((row & pivot_bit) != 0){
                row ^= value;
            }
        }
        basis[static_cast<std::size_t>(pivot)] = value;
        pivots |= pivot_bit;
        return true;
    }

    bool contains(UInt value) const{
        check_value(value, "library assertion fault: range violation (XorBasis::contains).");
        return reduce(value) == 0;
    }

    UInt maximize(UInt value = 0) const{
        check_value(value, "library assertion fault: range violation (XorBasis::maximize).");
        for(Mask pending = pivots & ~static_cast<Mask>(value); pending != 0; pending &= pending - 1){
            value ^= basis[std::countr_zero(pending)];
        }
        return value;
    }

    UInt minimize(UInt value) const{
        check_value(value, "library assertion fault: range violation (XorBasis::minimize).");
        return reduce(value);
    }

    UInt kth_smallest(unsigned long long k) const{
        const auto dimension = rank();
        if(dimension < std::numeric_limits<unsigned long long>::digits &&
            k >= (1ULL << dimension))[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (XorBasis::kth_smallest).");
        }
        UInt result = 0;
        for(Mask remaining = pivots; k != 0; remaining &= remaining - 1, k >>= 1){
            if(k & 1ULL) result ^= basis[std::countr_zero(remaining)];
        }
        return result;
    }

    std::vector<UInt> vectors() const{
        std::vector<UInt> result;
        result.reserve(static_cast<std::size_t>(rank()));
        for(Mask remaining = pivots; remaining != 0; remaining &= remaining - 1){
            result.push_back(basis[std::countr_zero(remaining)]);
        }
        return result;
    }

    void merge(const XorBasis& other){
        for(Mask remaining = other.pivots; remaining != 0; remaining &= remaining - 1){
            insert(other.basis[std::countr_zero(remaining)]);
        }
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_BIT_XOR_BASIS_HPP_INCLUDED
