#ifndef CPPLIB_SRC_ALGORITHM_STRING_PALINDROME_MANACHER_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_STRING_PALINDROME_MANACHER_HPP_INCLUDED

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace manacher_internal{

template<bool Even, class RadiusAt>
void fill_radii(const std::string& text, RadiusAt radius_at){
    constexpr int shift = Even ? 1 : 0;
    const int size = static_cast<int>(text.size());
    int left = 0, right = -1;
    // The gap before the first character has radius zero and needs no lookup.
    for(int center = shift; center < size; ++center){
        int radius = center > right ? 1 - shift
            : std::min(radius_at(left + (right - center) + shift), right - center + 1);
        const int limit = std::min(center + 1 - shift, size - center);
        while(radius < limit && text[center - radius - shift] == text[center + radius]){
            ++radius;
        }
        radius_at(center) = radius;
        if(right < center + radius - 1){
            left = center - radius + 1 - shift;
            right = center + radius - 1;
        }
    }
}

} // namespace manacher_internal

inline std::vector<int> manacher_odd(const std::string& s){
    std::vector<int> radii(static_cast<int>(s.size()));
    manacher_internal::fill_radii<false>(s, [&](int center) -> int& { return radii[center]; });
    return radii;
}

inline std::vector<int> manacher_even(const std::string& s){
    std::vector<int> radii(static_cast<int>(s.size()));
    manacher_internal::fill_radii<true>(s, [&](int center) -> int& { return radii[center]; });
    return radii;
}

inline std::pair<int, int> longest_palindrome(const std::string& s){
    const int n = (int)s.size();
    auto odd = manacher_odd(s);
    auto even = manacher_even(s);
    int best_l = 0, best_len = 0;
    for(int i = 0; i < n; i++){
        const int odd_len = 2 * odd[i] - 1;
        if(best_len < odd_len){
            best_len = odd_len;
            best_l = i - odd[i] + 1;
        }
        const int even_len = 2 * even[i];
        if(best_len < even_len){
            best_len = even_len;
            best_l = i - even[i];
        }
    }
    return {best_l, best_len};
}

#endif  // CPPLIB_SRC_ALGORITHM_STRING_PALINDROME_MANACHER_HPP_INCLUDED
