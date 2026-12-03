#ifndef CPPLIB_SRC_STRUCTURE_FENWICK_TREE_FENWICK_TREE_2D_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_FENWICK_TREE_FENWICK_TREE_2D_HPP_INCLUDED

#include <array>
#include <bit>
#include <type_traits>
#include "../array/static_or_vector.hpp"
#include <cstddef>
#include <stdexcept>
#include <vector>

template<class T, int MAX_H = -1, int MAX_W = -1>
struct FenwickTree2D{
    static_assert(MAX_H == -1 || MAX_H > 0);
    static_assert(MAX_W == -1 || MAX_W > 0);

    int _h, _w;
    cpplib_detail::StaticOrVector<T, (MAX_H < 0 || MAX_W < 0 ? -1 : (static_cast<std::ptrdiff_t>(MAX_H) + 1) * (static_cast<std::ptrdiff_t>(MAX_W) + 1))> data;

    explicit FenwickTree2D(int h = (MAX_H < 0 ? 0 : MAX_H), int w = (MAX_W < 0 ? 0 : MAX_W)) : _h(h), _w(w){
        if(_h < 0 || (MAX_H >= 0 && MAX_H < _h) || _w < 0 || (MAX_W >= 0 && MAX_W < _w)) [[unlikely]] {
            throw std::runtime_error("library assertion fault: range violation (constructor).");
        }
        data.resize((static_cast<std::size_t>(_h) + 1) * (MAX_W < 0 ? static_cast<std::size_t>(_w) + 1 : static_cast<std::size_t>(MAX_W) + 1));
        data.fill(T{});
    }

    explicit FenwickTree2D(const std::vector<std::vector<T>>& v)
        : FenwickTree2D(cpplib_detail::checked_int_size(v.size()), v.empty() ? 0 : cpplib_detail::checked_int_size(v[0].size())){
        for(int y = 0; y < _h; y++){
            if(v[y].size() != static_cast<std::size_t>(_w)) [[unlikely]] {
                throw std::runtime_error("library assertion fault: invalid shape (constructor).");
            }
        }
        const std::size_t h = static_cast<std::size_t>(_h), w = static_cast<std::size_t>(_w);
        for(std::size_t i = 1; i <= h; i++){
            for(std::size_t j = 1; j <= w; j++) data[index(i, j)] = v[i - 1][j - 1];
            for(std::size_t j = 1; j <= w; j++){
                const std::size_t k = j + (j & -j);
                if(k > w) continue;
                if constexpr(std::is_same_v<T, bool>) data[index(i, k)] = static_cast<T>(data[index(i, k)]) + data[index(i, j)];
                else data[index(i, k)] += data[index(i, j)];
            }
        }
        for(std::size_t i = 1; i <= h; i++){
            const std::size_t k = i + (i & -i);
            if(k > h) continue;
            for(std::size_t j = 1; j <= w; j++){
                if constexpr(std::is_same_v<T, bool>) data[index(k, j)] = static_cast<T>(data[index(k, j)]) + data[index(i, j)];
                else data[index(k, j)] += data[index(i, j)];
            }
        }
    }

    int height()const{
        return _h;
    }

    int width()const{
        return _w;
    }

    bool empty()const{
        return _h == 0 || _w == 0;
    }

    void add(int y, int x, const T& value){
        if(y < 0 || _h <= y || x < 0 || _w <= x) [[unlikely]] {
            throw std::runtime_error("library assertion fault: range violation (add).");
        }
        for(std::size_t i = static_cast<std::size_t>(y) + 1; i <= static_cast<std::size_t>(_h); i += i & -i){
            for(std::size_t j = static_cast<std::size_t>(x) + 1; j <= static_cast<std::size_t>(_w); j += j & -j){
                if constexpr(std::is_same_v<T, bool>) data[index(i, j)] = static_cast<T>(data[index(i, j)]) + value;
                else data[index(i, j)] += value;
            }
        }
    }

    T prefix_sum(int y, int x)const{
        if(y < 0 || _h < y || x < 0 || _w < x) [[unlikely]] {
            throw std::runtime_error("library assertion fault: range violation (prefix_sum).");
        }
        T res{};
        for(int i = y; i > 0; i -= i & -i){
            for(int j = x; j > 0; j -= j & -j){
                res += data[index(i, j)];
            }
        }
        return res;
    }

    T sum(int y1, int x1, int y2, int x2)const{
        if(y1 < 0 || y1 > y2 || _h < y2 || x1 < 0 || x1 > x2 || _w < x2) [[unlikely]] {
            throw std::runtime_error("library assertion fault: range violation (sum).");
        }
        if constexpr(std::is_integral_v<T> && !std::is_same_v<T, bool>){
            if(y1 == y2 || x1 == x2) return T{};
            // The common ancestors in the two prefix walks cancel.
            const auto common_ancestor = [](unsigned lower, unsigned upper){
                if(lower == 0) return 0;
                return static_cast<int>(lower & (~0U << std::bit_width(lower ^ upper)));
            };
            const int common_y = common_ancestor(y1, y2);
            const int common_x = common_ancestor(x1, x2);
            using Unsigned = std::make_unsigned_t<T>;
            const auto sum_row = [&](int y){
                const auto* row = data.data() + index(y, 0);
                Unsigned value{};
                for(int x = x2; x > common_x; x -= x & -x){
                    value += static_cast<Unsigned>(row[x]);
                }
                for(int x = x1; x > common_x; x -= x & -x){
                    value -= static_cast<Unsigned>(row[x]);
                }
                return value;
            };
            Unsigned value{};
            for(int y = y2; y > common_y; y -= y & -y) value += sum_row(y);
            for(int y = y1; y > common_y; y -= y & -y) value -= sum_row(y);
            return static_cast<T>(value);
        }else{
            return prefix_sum(y2, x2) - prefix_sum(y1, x2) - prefix_sum(y2, x1) + prefix_sum(y1, x1);
        }
    }

    T get(int y, int x)const{
        if(y < 0 || _h <= y || x < 0 || _w <= x) [[unlikely]] {
            throw std::runtime_error("library assertion fault: range violation (get).");
        }
        if constexpr(std::is_integral_v<T> && !std::is_same_v<T, bool>){
            using Unsigned = std::make_unsigned_t<T>;
            const int row_end = y + 1, column_end = x + 1;
            const int row_begin = row_end - (row_end & -row_end);
            const int column_begin = column_end - (column_end & -column_end);
            const auto column_value = [&](int row){
                Unsigned value = static_cast<Unsigned>(data[index(row, column_end)]);
                for(int column = x; column > column_begin; column -= column & -column){
                    value -= static_cast<Unsigned>(data[index(row, column)]);
                }
                return value;
            };
            Unsigned value = column_value(row_end);
            for(int row = y; row > row_begin; row -= row & -row){
                value -= column_value(row);
            }
            return static_cast<T>(value);
        }
        return sum(y, x, y + 1, x + 1);
    }

    void set(int y, int x, const T& value){
        if(y < 0 || _h <= y || x < 0 || _w <= x) [[unlikely]] {
            throw std::runtime_error("library assertion fault: range violation (set).");
        }
        add(y, x, value - get(y, x));
    }

    private:
        constexpr std::size_t index(std::size_t y, std::size_t x) const{
            return static_cast<std::size_t>(y) * (MAX_W < 0 ? static_cast<std::size_t>(_w) + 1 : static_cast<std::size_t>(MAX_W) + 1) + x;
        }
};

#endif  // CPPLIB_SRC_STRUCTURE_FENWICK_TREE_FENWICK_TREE_2D_HPP_INCLUDED
