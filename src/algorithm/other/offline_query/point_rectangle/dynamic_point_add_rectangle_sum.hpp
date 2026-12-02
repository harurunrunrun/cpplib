#ifndef CPPLIB_SRC_ALGORITHM_OTHER_OFFLINE_QUERY_POINT_RECTANGLE_DYNAMIC_POINT_ADD_RECTANGLE_SUM_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_OFFLINE_QUERY_POINT_RECTANGLE_DYNAMIC_POINT_ADD_RECTANGLE_SUM_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <vector>

template<class T, class Coordinate = long long>
class DynamicPointAddRectangleSum{
    struct Bucket{
        std::vector<int> ranks;
        std::vector<T> bit;

        std::size_t lower(int rank) const{
            return static_cast<std::size_t>(
                std::lower_bound(ranks.begin(), ranks.end(), rank) - ranks.begin()
            );
        }
        void add(std::size_t index, const T& value){
            for(; index < bit.size(); index += index & -index) bit[index] += value;
        }
        T prefix(std::size_t index) const{
            T result{};
            for(; index > 0; index -= index & -index) result += bit[index];
            return result;
        }
        T interval(int low_rank, int high_rank) const{
            std::size_t low = lower(low_rank), high = lower(high_rank);
            T result{};
            while(low != high){
                if(high > low){
                    result += bit[high];
                    high -= high & -high;
                }else{
                    result = result - bit[low];
                    low -= low & -low;
                }
            }
            return result;
        }
    };
    struct PointRoute{
        std::size_t x_rank;
        std::size_t offset;
    };
    std::vector<Coordinate> x_coordinates, y_coordinates;
    std::vector<std::pair<Coordinate, Coordinate>> reserved_points;
    std::vector<PointRoute> routes;
    std::vector<int> positions;
    std::vector<Bucket> buckets;
    bool built = false;

    void require_built() const{
        if(!built)[[unlikely]]{
            throw std::runtime_error("library assertion fault: DynamicPointAddRectangleSum is not built.");
        }
    }
    static std::size_t lower(const std::vector<Coordinate>& coordinates, const Coordinate& value){
        return static_cast<std::size_t>(
            std::lower_bound(coordinates.begin(), coordinates.end(), value) - coordinates.begin()
        );
    }
    static std::size_t upper(const std::vector<Coordinate>& coordinates, const Coordinate& value){
        return static_cast<std::size_t>(
            std::upper_bound(coordinates.begin(), coordinates.end(), value) - coordinates.begin()
        );
    }
    T prefix(std::size_t x, int y) const{
        T result{};
        for(; x > 0; x -= x & -x) result += buckets[x].prefix(buckets[x].lower(y));
        return result;
    }

public:
    DynamicPointAddRectangleSum() = default;

    void reserve_point(Coordinate x, Coordinate y){
        if(built)[[unlikely]]{
            throw std::runtime_error("library assertion fault: DynamicPointAddRectangleSum is already built.");
        }
        reserved_points.emplace_back(x, y);
    }

    void build(){
        if(built)[[unlikely]]{
            throw std::runtime_error("library assertion fault: DynamicPointAddRectangleSum is already built.");
        }
        std::sort(reserved_points.begin(), reserved_points.end());
        reserved_points.erase(
            std::unique(reserved_points.begin(), reserved_points.end()), reserved_points.end()
        );
        const std::size_t count = reserved_points.size();
        if(count > static_cast<std::size_t>(std::numeric_limits<int>::max())){
            throw std::length_error("too many reserved rectangle points");
        }
        x_coordinates.clear();
        x_coordinates.reserve(count);
        routes.resize(count);
        for(std::size_t id = 0; id < count; ++id){
            const auto& x = reserved_points[id].first;
            if(x_coordinates.empty() || x_coordinates.back() != x) x_coordinates.push_back(x);
            routes[id].x_rank = x_coordinates.size();
        }
        buckets.clear();
        buckets.resize(x_coordinates.size() + 1);
        std::vector<int> bucket_sizes(buckets.size());
        std::size_t needed = 0;
        for(auto& route: routes){
            route.offset = needed;
            std::size_t path_size = 0;
            for(std::size_t x = route.x_rank; x < buckets.size(); x += x & -x){
                ++bucket_sizes[x];
                ++path_size;
            }
            if(path_size > positions.max_size() - needed){
                throw std::length_error("too many rectangle update positions");
            }
            needed += path_size;
        }
        positions.resize(needed);

        // 全点を y の昇順で配ると、各 Fenwick 木の座標も昇順になる。
        std::vector<int> y_order(count);
        std::iota(y_order.begin(), y_order.end(), 0);
        const auto compare_y = [&](int l, int r){
            return reserved_points[l].second < reserved_points[r].second;
        };
        if(x_coordinates.size() > 1) std::sort(y_order.begin(), y_order.end(), compare_y);
        y_coordinates.clear();
        y_coordinates.reserve(count);
        for(int id: y_order){
            const auto& y = reserved_points[id].second;
            if(y_coordinates.empty() || y_coordinates.back() != y) y_coordinates.push_back(y);
        }
        for(std::size_t x = 1; x < buckets.size(); ++x){
            buckets[x].ranks.reserve(std::min<std::size_t>(bucket_sizes[x], y_coordinates.size()));
        }
        int rank = 0;
        for(int id: y_order){
            if(y_coordinates[rank] != reserved_points[id].second) ++rank;
            std::size_t offset = routes[id].offset;
            for(std::size_t x = routes[id].x_rank; x < buckets.size(); x += x & -x){
                auto& ranks = buckets[x].ranks;
                if(ranks.empty() || ranks.back() != rank) ranks.push_back(rank);
                positions[offset++] = static_cast<int>(ranks.size());
            }
        }
        for(std::size_t x = 1; x < buckets.size(); ++x){
            buckets[x].bit.resize(buckets[x].ranks.size() + 1);
        }
        built = true;
    }

    void add(Coordinate x, Coordinate y, const T& value){
        require_built();
        const std::pair key{x, y};
        const auto point = std::lower_bound(reserved_points.begin(), reserved_points.end(), key);
        if(point == reserved_points.end() || *point != key)[[unlikely]]{
            throw std::runtime_error("library assertion fault: unknown coordinate (DynamicPointAddRectangleSum).");
        }
        const auto& route = routes[point - reserved_points.begin()];
        std::size_t offset = route.offset;
        for(std::size_t rank = route.x_rank; rank < buckets.size(); rank += rank & -rank){
            buckets[rank].add(positions[offset++], value);
        }
    }

    T prefix_sum_less(Coordinate x, Coordinate y) const{
        require_built();
        return prefix(lower(x_coordinates, x), static_cast<int>(lower(y_coordinates, y)));
    }

    T prefix_sum_leq(Coordinate x, Coordinate y) const{
        require_built();
        return prefix(upper(x_coordinates, x), static_cast<int>(upper(y_coordinates, y)));
    }

    T sum(Coordinate x1, Coordinate y1, Coordinate x2, Coordinate y2) const{
        require_built();
        std::size_t left = lower(x_coordinates, x1), right = lower(x_coordinates, x2);
        T result{};
        if(left == right) return result;
        const int low = static_cast<int>(lower(y_coordinates, y1));
        const int high = static_cast<int>(lower(y_coordinates, y2));
        if(low == high) return result;
        if(x_coordinates.size() == 1){
            const T range = buckets[1].prefix(high) - buckets[1].prefix(low);
            return right > left ? range : result - range;
        }
        while(left != right){
            if(right > left){
                result += buckets[right].interval(low, high);
                right -= right & -right;
            }else{
                result = result - buckets[left].interval(low, high);
                left -= left & -left;
            }
        }
        return result;
    }
};

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_OFFLINE_QUERY_POINT_RECTANGLE_DYNAMIC_POINT_ADD_RECTANGLE_SUM_HPP_INCLUDED
