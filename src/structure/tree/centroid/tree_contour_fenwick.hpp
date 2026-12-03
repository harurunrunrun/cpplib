#ifndef CPPLIB_SRC_STRUCTURE_TREE_CENTROID_TREE_CONTOUR_FENWICK_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_TREE_CENTROID_TREE_CONTOUR_FENWICK_HPP_INCLUDED
#include "../../array/static_or_vector.hpp"

#include <algorithm>
#include <limits>
#include <span>
#include <tuple>
#include <type_traits>
#include <variant>
#include <vector>
#include "centroid_distance_index.hpp"

// RangeAdd=false: point increments and distance-interval sums.
// RangeAdd=true: distance-interval increments and point values.
template<class T, class Distance, int MAX_SIZE = -1, bool RangeAdd = false>
class TreeContourFenwick{
    struct Bucket{
        using UnsignedDistance = std::make_unsigned_t<std::conditional_t<
            std::is_same_v<Distance, bool>, unsigned char, Distance
        >>;
        struct Consecutive{ Distance first, last; };
        std::variant<std::monostate, Consecutive, std::vector<Distance>> coordinates;
        std::span<T> bit;

        static UnsignedDistance difference(Distance high, Distance low){
            return static_cast<UnsignedDistance>(
                static_cast<UnsignedDistance>(high) - static_cast<UnsignedDistance>(low)
            );
        }
        void observe(Distance distance, bool unit_steps){
            if(!unit_steps){
                if(std::holds_alternative<std::monostate>(coordinates)){
                    coordinates.template emplace<std::vector<Distance>>();
                }
                std::get<std::vector<Distance>>(coordinates).push_back(distance);
            }else if(auto* bounds = std::get_if<Consecutive>(&coordinates)){
                bounds->first = std::min(bounds->first, distance);
                bounds->last = std::max(bounds->last, distance);
            }else{
                coordinates = Consecutive{distance, distance};
            }
        }
        std::size_t build_coordinates(){
            if(const auto* bounds = std::get_if<Consecutive>(&coordinates)){
                // 0・1 の辺では、最遠点へのパスだけで途中の全距離が現れる。
                return static_cast<std::size_t>(difference(bounds->last, bounds->first)) + 2;
            }else if(auto* values = std::get_if<std::vector<Distance>>(&coordinates)){
                std::sort(values->begin(), values->end());
                values->erase(std::unique(values->begin(), values->end()), values->end());
                const auto count = values->size();
                if(difference(values->back(), values->front()) == values->size() - 1){
                    coordinates = Consecutive{values->front(), values->back()};
                }
                return count + 1;
            }
            return 0;
        }
        int coordinate_count() const{ return bit.empty() ? 0 : static_cast<int>(bit.size() - 1); }
        int lower(Distance x) const{
            if(const auto* bounds = std::get_if<Consecutive>(&coordinates)){
                if(x <= bounds->first) return 0;
                if(bounds->last < x) return coordinate_count();
                return static_cast<int>(difference(x, bounds->first));
            }
            const auto* values = std::get_if<std::vector<Distance>>(&coordinates);
            if(values == nullptr || x <= values->front()) return 0;
            if(values->back() < x) return coordinate_count();
            return static_cast<int>(std::lower_bound(values->begin(), values->end(), x) - values->begin());
        }
        int lower_shifted(Distance x, Distance shift) const{
            if constexpr(std::is_signed_v<Distance>){
                if(shift >= 0){
                    if(x < std::numeric_limits<Distance>::lowest() + shift) return 0;
                }else if(x > std::numeric_limits<Distance>::max() + shift){
                    return coordinate_count();
                }
            }else if(x < shift){
                return 0;
            }
            return lower(static_cast<Distance>(x - shift));
        }
        void add(int p, const T& x){
            const int n = cpplib_detail::checked_int_size(bit.size());
            for(++p; p < n; p += p & -p) bit[p] += x;
        }
        T prefix(int p) const{ T s{}; for(; p; p -= p & -p) s += bit[p]; return s; }
        T interval(Distance l, Distance r, Distance shift) const{
            int left = lower_shifted(l, shift), right = lower_shifted(r, shift);
            if constexpr(std::is_integral_v<T> && sizeof(T) >= sizeof(unsigned)){
                using Unsigned = std::make_unsigned_t<T>;
                Unsigned sum = 0;
                while(left != right){
                    if(left < right){
                        sum += static_cast<Unsigned>(bit[right]);
                        right &= right - 1;
                    }else{
                        sum -= static_cast<Unsigned>(bit[left]);
                        left &= left - 1;
                    }
                }
                return static_cast<T>(sum);
            }else return prefix(right) - prefix(left);
        }
        void range_add(Distance l, Distance r, Distance shift, const T& x){
            const int left = lower_shifted(l, shift), right = lower_shifted(r, shift);
            if(left == right) return;
            add(left, x);
            add(right, -x);
        }
        T point(Distance x) const{ return prefix(lower(x) + 1); }
        // bit[p + 1] に各座標の値を直接積んだ後、Fenwick を線形時間で組み立てる
        void build_fenwick(){
            const int n = cpplib_detail::checked_int_size(bit.size());
            for(int i = 1; i < n; ++i){
                const int j = i + (i & -i);
                if(j < n) bit[j] += bit[i];
            }
        }
    };
    CentroidDistanceIndex<Distance, MAX_SIZE> index;
    std::vector<Bucket> buckets;
    std::vector<T> bit_storage;
    std::vector<T> initial;
public:
    TreeContourFenwick(const std::vector<T>& values,
                      const std::vector<std::tuple<int, int, Distance>>& edges):
        index(cpplib_detail::checked_int_size(values.size())),
        initial(RangeAdd ? values : std::vector<T>{}){
        bool unit_steps = true;
        for(auto [u, v, w]: edges){
            index.add_edge(u, v, w);
            if(w != Distance{0} && w != Distance{1}) unit_steps = false;
        }
        index.build();
        buckets.resize(values.size() + index.branch_count());
        for(int v = 0; v < size(); ++v) for(const auto& e: index.entries(v)){
            buckets[e.centroid].observe(e.distance, unit_steps);
            if(e.branch != -1 && e.centroid != v) buckets[size() + e.branch].observe(e.distance, unit_steps);
        }
        {
            std::vector<std::size_t> lengths;
            lengths.reserve(buckets.size());
            std::size_t total = 0;
            for(auto& bucket: buckets){
                const auto length = bucket.build_coordinates();
                if(length > bit_storage.max_size() - total) throw std::length_error("contour storage too large");
                lengths.push_back(length);
                total += length;
            }
            bit_storage.resize(total);
            auto remaining = std::span<T>(bit_storage);
            for(std::size_t i = 0; i < buckets.size(); ++i){
                buckets[i].bit = remaining.first(lengths[i]);
                remaining = remaining.subspan(lengths[i]);
            }
        }
        if constexpr(!RangeAdd){
            for(int v = 0; v < size(); ++v) for(const auto& e: index.entries(v)){
                auto& a = buckets[e.centroid]; a.bit[a.lower(e.distance) + 1] += values[v];
                if(e.branch != -1 && e.centroid != v){ auto& b = buckets[size() + e.branch]; b.bit[b.lower(e.distance) + 1] += values[v]; }
            }
            for(auto& b: buckets) b.build_fenwick();
        }
    }
    int size() const{ return index.size(); }
    void point_add(int v, const T& x) requires(!RangeAdd){
        for(const auto& e: index.entries(v)){
            auto& a = buckets[e.centroid]; a.add(a.lower(e.distance), x);
            if(e.branch != -1 && e.centroid != v){ auto& b = buckets[size() + e.branch]; b.add(b.lower(e.distance), x); }
        }
    }
    T contour_sum(int v, Distance l, Distance r) const requires(!RangeAdd){
        if(l > r) throw std::invalid_argument("contour interval");
        T answer{};
        for(const auto& e: index.entries(v)){
            answer += buckets[e.centroid].interval(l, r, e.distance);
            if(e.branch != -1 && e.centroid != v) answer -= buckets[size() + e.branch].interval(l, r, e.distance);
        }
        return answer;
    }
    void contour_add(int v, Distance l, Distance r, const T& x) requires(RangeAdd){
        if(l > r) throw std::invalid_argument("contour interval");
        for(const auto& e: index.entries(v)){
            buckets[e.centroid].range_add(l, r, e.distance, x);
            if(e.branch != -1 && e.centroid != v) buckets[size() + e.branch].range_add(l, r, e.distance, -x);
        }
    }
    T point_get(int v) const requires(RangeAdd){
        T answer = initial.at(v);
        for(const auto& e: index.entries(v)){
            answer += buckets[e.centroid].point(e.distance);
            if(e.branch != -1 && e.centroid != v) answer += buckets[size() + e.branch].point(e.distance);
        }
        return answer;
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_TREE_CENTROID_TREE_CONTOUR_FENWICK_HPP_INCLUDED
