#ifndef CPPLIB_SRC_STRUCTURE_TREE_CENTROID_TREE_CONTOUR_FENWICK_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_TREE_CENTROID_TREE_CONTOUR_FENWICK_HPP_INCLUDED
#include "../../array/static_or_vector.hpp"

#include <algorithm>
#include <limits>
#include <tuple>
#include <type_traits>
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
        std::vector<Distance> coordinates;
        std::vector<T> bit;

        static UnsignedDistance difference(Distance high, Distance low){
            return static_cast<UnsignedDistance>(
                static_cast<UnsignedDistance>(high) - static_cast<UnsignedDistance>(low)
            );
        }
        void observe(Distance distance, bool unit_steps){
            if(!unit_steps){
                coordinates.push_back(distance);
            }else if(coordinates.empty()){
                coordinates.assign(2, distance);
            }else{
                if(distance < coordinates.front()) coordinates.front() = distance;
                if(coordinates.back() < distance) coordinates.back() = distance;
            }
        }
        void build(bool unit_steps){
            if(coordinates.empty()) return;
            if(unit_steps){
                // 0・1 の辺では、最遠点へのパスだけで途中の全距離が現れる。
                bit.resize(static_cast<std::size_t>(difference(coordinates.back(), coordinates.front())) + 2);
                return;
            }
            std::sort(coordinates.begin(), coordinates.end());
            coordinates.erase(std::unique(coordinates.begin(), coordinates.end()), coordinates.end());
            bit.resize(coordinates.size() + 1);
        }
        int coordinate_count() const{ return bit.empty() ? 0 : static_cast<int>(bit.size() - 1); }
        int lower(Distance x) const{
            if(coordinates.empty() || x <= coordinates.front()) return 0;
            const int count = coordinate_count();
            if(coordinates.back() < x) return count;
            if(difference(coordinates.back(), coordinates.front()) == static_cast<std::size_t>(count - 1)){
                return static_cast<int>(difference(x, coordinates.front()));
            }
            return static_cast<int>(std::lower_bound(coordinates.begin(), coordinates.end(), x) - coordinates.begin());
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
            return prefix(lower_shifted(r, shift)) - prefix(lower_shifted(l, shift));
        }
        void range_add(Distance l, Distance r, Distance shift, const T& x){
            add(lower_shifted(l, shift), x);
            add(lower_shifted(r, shift), -x);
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
        for(auto& b: buckets) b.build(unit_steps);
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
