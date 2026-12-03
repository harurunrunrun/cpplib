#ifndef CPPLIB_SRC_ALGORITHM_MATH_SEQUENCE_LINEAR_RECURRENCE_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_SEQUENCE_LINEAR_RECURRENCE_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <vector>

#include "../../fft/transform/montgomery_ntt.hpp"

namespace linear_recurrence_internal{

template<class T, int MAX_DEGREE>
struct BostanMoriWorkspace{
    std::array<T, static_cast<std::size_t>(MAX_DEGREE)> p{};
    std::array<T, static_cast<std::size_t>(MAX_DEGREE) + 1> q{};
    std::array<T, static_cast<std::size_t>(MAX_DEGREE) + 1> q_negative{};
    std::array<T, static_cast<std::size_t>(MAX_DEGREE)> next_p{};
    std::array<T, static_cast<std::size_t>(MAX_DEGREE) + 1> next_q{};
    std::array<T, static_cast<std::size_t>(2) * MAX_DEGREE + 1> product{};
};

template<class T>
struct BostanMoriWorkspace<T, -1>{
    std::vector<T> p, q, q_negative, next_p, next_q, product;
    explicit BostanMoriWorkspace(int degree): p(degree), q(degree + 1),
        q_negative(degree + 1), next_p(degree), next_q(degree + 1),
        product(static_cast<std::size_t>(degree) * 2 + 1){}
};

template<class T, int MAX_DEGREE>
T bostan_mori_fixed(
    const T* initial,
    const T* coefficient,
    int degree,
    std::uint64_t index
){
    if(degree == 0) return T{};
    if(index < static_cast<std::uint64_t>(degree)){
        return initial[static_cast<std::size_t>(index)];
    }

    auto workspace = [degree]{
        if constexpr(MAX_DEGREE == -1){
            return std::make_unique<BostanMoriWorkspace<T, -1>>(degree);
        }else{
            return std::make_unique<BostanMoriWorkspace<T, MAX_DEGREE>>();
        }
    }();
    workspace->q[0] = T(1);
    for(int i = 0; i < degree; ++i){
        workspace->q[static_cast<std::size_t>(i + 1)] =
            -coefficient[static_cast<std::size_t>(i)];
    }
    for(int i = 0; i < degree; ++i){
        T value = initial[static_cast<std::size_t>(i)];
        for(int j = 1; j <= i; ++j){
            value += workspace->q[static_cast<std::size_t>(j)] *
                initial[static_cast<std::size_t>(i - j)];
        }
        workspace->p[static_cast<std::size_t>(i)] = value;
    }

    while(index != 0){
        for(int i = 0; i <= degree; ++i){
            workspace->q_negative[static_cast<std::size_t>(i)] =
                (i & 1) ? -workspace->q[static_cast<std::size_t>(i)] :
                    workspace->q[static_cast<std::size_t>(i)];
        }

        std::fill_n(workspace->product.begin(), 2 * degree, T{});
        for(int i = 0; i < degree; ++i){
            const T value = workspace->p[static_cast<std::size_t>(i)];
            for(int j = 0; j <= degree; ++j){
                workspace->product[static_cast<std::size_t>(i + j)] +=
                    value * workspace->q_negative[static_cast<std::size_t>(j)];
            }
        }
        const int parity = static_cast<int>(index & 1);
        for(int i = 0; i < degree; ++i){
            workspace->next_p[static_cast<std::size_t>(i)] =
                workspace->product[static_cast<std::size_t>(2 * i + parity)];
        }

        std::fill_n(workspace->product.begin(), 2 * degree + 1, T{});
        for(int i = 0; i <= degree; ++i){
            const T value = workspace->q[static_cast<std::size_t>(i)];
            for(int j = 0; j <= degree; ++j){
                workspace->product[static_cast<std::size_t>(i + j)] +=
                    value * workspace->q_negative[static_cast<std::size_t>(j)];
            }
        }
        for(int i = 0; i <= degree; ++i){
            workspace->next_q[static_cast<std::size_t>(i)] =
                workspace->product[static_cast<std::size_t>(2 * i)];
        }
        std::copy_n(workspace->next_p.begin(), degree, workspace->p.begin());
        std::copy_n(workspace->next_q.begin(), degree + 1, workspace->q.begin());
        index >>= 1;
    }
    return workspace->p[0];
}

template<int MOD>
Modint<MOD> bostan_mori_native(
    const std::vector<Modint<MOD>>& numerator,
    const std::vector<Modint<MOD>>& denominator,
    std::uint64_t index
){
    using Residue = montgomery_ntt_internal::Residue<MOD>;
    if(index == 0) return numerator[0];
    const std::size_t degree = denominator.size() - 1;
    const std::size_t half = std::bit_ceil(degree);
    const std::size_t length = 2 * half;
    std::vector<Residue> p(length), q(length);
    for(std::size_t i = 0; i < numerator.size(); ++i) p[i] = Residue(numerator[i].val());
    for(std::size_t i = 0; i < denominator.size(); ++i) q[i] = Residue(denominator[i].val());
    Residue tail = degree == half ? q[half] : Residue{};
    static const Residue inverse_two = Residue(2).inv();
    const Residue inverse_root = convolution_internal::transform_roots<MOD, Residue, true>()[
        std::countr_zero(length)
    ];
    std::vector<Residue> twist(half), inverse_twist(half), scratch(half);
    const Residue root = convolution_internal::transform_roots<MOD, Residue, false>()[
        std::countr_zero(length)
    ];
    twist[0] = Residue(1);
    inverse_twist[0] = inverse_two;
    for(std::size_t i = 1; i < half; ++i){
        twist[i] = twist[i - 1] * root;
        inverse_twist[i] = inverse_twist[i - 1] * inverse_root;
    }
    convolution_internal::bit_reverse_permute(inverse_twist);
    const auto extend_spectrum = [&](std::vector<Residue>& spectrum, Residue highest){
        // The first half already holds the evaluations at even powers of the root.
        std::copy_n(spectrum.begin(), half, scratch.begin());
        montgomery_ntt_internal::inverse_bit_reversed<MOD>(scratch);
        // The highest coefficient aliases into the constant term at even roots.
        // It contributes with the opposite sign at odd roots.
        scratch[0] -= highest + highest;
        for(std::size_t i = 0; i < half; ++i) scratch[i] *= twist[i];
        montgomery_ntt_internal::forward_bit_reversed<MOD>(scratch);
        std::copy(scratch.begin(), scratch.end(), spectrum.begin() + half);
    };

    montgomery_ntt_internal::forward_bit_reversed<MOD>(p);
    montgomery_ntt_internal::forward_bit_reversed<MOD>(q);
    while(index > 1){
        const bool odd = (index & 1U) != 0;
        for(std::size_t i = 0; i < half; ++i){
            // In bit-reversed order each pair evaluates at opposite roots.
            const Residue q_positive = q[2 * i], q_negative = q[2 * i + 1];
            const Residue positive = p[2 * i] * q_negative;
            const Residue negative = p[2 * i + 1] * q_positive;
            p[i] = odd ? (positive - negative) * inverse_twist[i]
                       : (positive + negative) * inverse_two;
            q[i] = q_positive * q_negative;
        }
        index >>= 1;
        tail *= tail;
        if(half == 1) tail = Residue{} - tail;
        extend_spectrum(p, Residue{});
        extend_spectrum(q, tail);
    }
    // The last index bit is one. Averaging the extracted spectrum gives its constant term.
    Residue constant{};
    for(std::size_t i = 0; i < half; ++i){
        constant += (p[2 * i] * q[2 * i + 1] - p[2 * i + 1] * q[2 * i]) * inverse_twist[i];
    }
    constant *= Residue(half).inv();
    return Modint<MOD>::raw(constant.value());
}

} // namespace linear_recurrence_internal

template<class T, int MAX_DEGREE = -1>
struct LinearRecurrence{
    static_assert(MAX_DEGREE >= -1);

private:
    int _degree = 0;
    using Storage = std::conditional_t<MAX_DEGREE == -1, std::vector<T>,
        std::array<T, static_cast<std::size_t>(MAX_DEGREE < 0 ? 0 : MAX_DEGREE)>>;
    Storage _initial{};
    Storage _coefficient{};

    static void check_degree(int degree){
        if(degree < 0 || degree > (std::numeric_limits<int>::max() - 1) / 2 || (MAX_DEGREE >= 0 && MAX_DEGREE < degree))[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: capacity violation (LinearRecurrence)."
            );
        }
    }

public:
    LinearRecurrence() = default;

    LinearRecurrence(const T* initial, const T* coefficient, int degree):
        _degree(degree){
        check_degree(degree);
        if(degree != 0 && (initial == nullptr || coefficient == nullptr))[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: null pointer (LinearRecurrence)."
            );
        }
        if constexpr(MAX_DEGREE == -1){
            _initial.resize(static_cast<std::size_t>(degree));
            _coefficient.resize(static_cast<std::size_t>(degree));
        }
        if(degree != 0){
            std::copy_n(initial, degree, _initial.begin());
            std::copy_n(coefficient, degree, _coefficient.begin());
        }
    }

    LinearRecurrence(
        const std::vector<T>& initial,
        const std::vector<T>& coefficient
    ){
        if(initial.size() != coefficient.size())[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: size violation (LinearRecurrence)."
            );
        }
        if constexpr(MAX_DEGREE != -1) if(initial.size() > static_cast<std::size_t>(MAX_DEGREE))[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: capacity violation (LinearRecurrence)."
            );
        }
        if(initial.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))
            throw std::length_error("linear recurrence degree overflow");
        _degree = static_cast<int>(initial.size());
        check_degree(_degree);
        if constexpr(MAX_DEGREE == -1){
            _initial.resize(initial.size());
            _coefficient.resize(initial.size());
        }
        std::copy_n(initial.begin(), _degree, _initial.begin());
        std::copy_n(coefficient.begin(), _degree, _coefficient.begin());
    }

    int degree() const{ return _degree; }

    const T& initial_value(int index) const{
        if(index < 0 || _degree <= index)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: range violation (initial_value)."
            );
        }
        return _initial[static_cast<std::size_t>(index)];
    }

    const T& coefficient(int index) const{
        if(index < 0 || _degree <= index)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: range violation (coefficient)."
            );
        }
        return _coefficient[static_cast<std::size_t>(index)];
    }

    T kth_term(std::uint64_t index) const{
        return linear_recurrence_internal::bostan_mori_fixed<T, MAX_DEGREE>(
            _initial.data(), _coefficient.data(), _degree, index
        );
    }
};

template<class T, int MAX_DEGREE = -1>
LinearRecurrence<T, MAX_DEGREE> berlekamp_massey(
    const T* sequence,
    int sequence_size
){
    static_assert(MAX_DEGREE >= -1);
    if(sequence_size < 0 || (sequence_size != 0 && sequence == nullptr))[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: invalid input (berlekamp_massey)."
        );
    }

    using Coefficients = std::conditional_t<MAX_DEGREE == -1, std::vector<T>,
        std::array<T, static_cast<std::size_t>(MAX_DEGREE < 0 ? 0 : MAX_DEGREE + 1)>>;
    Coefficients current{}, previous{}, backup{};
    if constexpr(MAX_DEGREE == -1){
        current.resize(static_cast<std::size_t>(sequence_size) + 1);
        previous.resize(current.size());
        backup.resize(current.size());
    }
    current[0] = previous[0] = T(1);
    int current_size = 1;
    int previous_size = 1;
    int degree = 0;
    int shift = 1;
    T last_difference = T(1);

    for(int i = 0; i < sequence_size; ++i){
        T difference = sequence[static_cast<std::size_t>(i)];
        for(int j = 1; j <= degree; ++j){
            difference += current[static_cast<std::size_t>(j)] *
                sequence[static_cast<std::size_t>(i - j)];
        }
        if(difference == T{}){
            ++shift;
            continue;
        }

        std::copy_n(current.begin(), current_size, backup.begin());
        const int backup_size = current_size;
        const int required_size = previous_size + shift;
        if constexpr(MAX_DEGREE != -1) if(MAX_DEGREE + 1 < required_size)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: capacity violation (berlekamp_massey)."
            );
        }
        current_size = std::max(current_size, required_size);
        const T multiplier = difference / last_difference;
        for(int j = 0; j < previous_size; ++j){
            current[static_cast<std::size_t>(j + shift)] -=
                multiplier * previous[static_cast<std::size_t>(j)];
        }

        if(2 * degree <= i){
            degree = i + 1 - degree;
            if constexpr(MAX_DEGREE != -1) if(MAX_DEGREE < degree)[[unlikely]]{
                throw std::runtime_error(
                    "library assertion fault: capacity violation (berlekamp_massey)."
                );
            }
            std::copy_n(backup.begin(), backup_size, previous.begin());
            previous_size = backup_size;
            last_difference = difference;
            shift = 1;
        }else{
            ++shift;
        }
    }

    using InitialStorage = std::conditional_t<MAX_DEGREE == -1, std::vector<T>,
        std::array<T, static_cast<std::size_t>(MAX_DEGREE < 0 ? 0 : MAX_DEGREE)>>;
    InitialStorage initial{}, coefficient{};
    if constexpr(MAX_DEGREE == -1){
        initial.resize(static_cast<std::size_t>(degree));
        coefficient.resize(initial.size());
    }
    for(int i = 0; i < degree; ++i){
        initial[static_cast<std::size_t>(i)] = sequence[static_cast<std::size_t>(i)];
        coefficient[static_cast<std::size_t>(i)] =
            -current[static_cast<std::size_t>(i + 1)];
    }
    return LinearRecurrence<T, MAX_DEGREE>(initial.data(), coefficient.data(), degree);
}

template<class T, int MAX_DEGREE = -1>
LinearRecurrence<T, MAX_DEGREE> berlekamp_massey(
    const std::vector<T>& sequence
){
    return berlekamp_massey<T, MAX_DEGREE>(
        sequence.data(), static_cast<int>(sequence.size())
    );
}

template<int MOD>
Modint<MOD> bostan_mori(
    const std::vector<Modint<MOD>>& initial,
    const std::vector<Modint<MOD>>& coefficient,
    std::uint64_t index
){
    using mint = Modint<MOD>;
    if(initial.size() != coefficient.size())[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: size violation (bostan_mori)."
        );
    }
    const std::size_t degree = initial.size();
    if(degree == 0) return mint{};
    if(index < degree) return initial[static_cast<std::size_t>(index)];

    std::vector<mint> q(degree + 1);
    q[0] = mint(1);
    for(std::size_t i = 0; i < degree; ++i) q[i + 1] = -coefficient[i];
    std::vector<mint> p = arbitrary_mod_convolution(initial, q);
    p.resize(degree);

    if constexpr(convolution_internal::native_ntt_modulus<MOD>){
        constexpr std::size_t max_length =
            std::size_t{1} << std::countr_zero(static_cast<unsigned>(MOD - 1));
        if(degree >= 64 && degree < max_length / 2){
            return linear_recurrence_internal::bostan_mori_native<MOD>(p, q, index);
        }
    }

    std::vector<mint> q_negative(degree + 1);
    while(index != 0){
        for(std::size_t i = 0; i <= degree; ++i){
            q_negative[i] = (i & 1) ? -q[i] : q[i];
        }
        const std::vector<mint> product_p = arbitrary_mod_convolution(p, q_negative);
        const std::vector<mint> product_q = arbitrary_mod_convolution(q, q_negative);
        const std::size_t parity = static_cast<std::size_t>(index & 1);
        for(std::size_t i = 0; i < degree; ++i) p[i] = product_p[2 * i + parity];
        for(std::size_t i = 0; i <= degree; ++i) q[i] = product_q[2 * i];
        index >>= 1;
    }
    return p[0];
}

#endif  // CPPLIB_SRC_ALGORITHM_MATH_SEQUENCE_LINEAR_RECURRENCE_HPP_INCLUDED
