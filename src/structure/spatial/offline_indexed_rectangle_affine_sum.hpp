#ifndef CPPLIB_SRC_STRUCTURE_SPATIAL_OFFLINE_INDEXED_RECTANGLE_AFFINE_SUM_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_SPATIAL_OFFLINE_INDEXED_RECTANGLE_AFFINE_SUM_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <cstdint>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../array/static_or_vector.hpp"
#include "../types/monoid/common_monoids.hpp"

// Coordinates of every point are registered before construction. Point IDs are
// independent even at equal coordinates; inactive points ignore past actions.
template<class T>
class OfflineIndexedRectangleAffineSum{
public:
    using coordinate_type = std::int64_t;

private:
    static constexpr int leaf_capacity = 8;
    static constexpr bool modular = common_monoid_internal::is_static_modint<T>;

    struct Point{
        coordinate_type x = 0, y = 0;
        int leaf = -1;
        bool active = false;
        T value{};
    };
    struct Node{
        coordinate_type xl = 0, xr = 0, yl = 0, yr = 0;
        // Child indices for internal nodes, or the half-open point interval for leaves.
        std::array<int, 2> links{-1, -1};
        int parent = -1, count = 0;
        T sum{}, multiplier{}, addend{};
        bool has_action = false, leaf = false;
    };
    struct Aggregate{
        T sum{};
        int count = 0;
    };

    std::vector<Node> nodes;
    std::vector<Point> points;
    std::vector<int> point_by_id;
    int root = -1;

    int build(
        const std::vector<std::pair<coordinate_type, coordinate_type>>& coordinates,
        std::vector<int>& ids, int l, int r, bool split_by_y, int parent
    ){
        if(l == r) return -1;
        const int v = static_cast<int>(nodes.size());
        nodes.emplace_back();
        nodes[v].parent = parent;
        if(r - l <= leaf_capacity){
            auto& node = nodes[v];
            node.links = {l, r};
            node.leaf = true;
            node.xl = node.xr = coordinates[ids[l]].first;
            node.yl = node.yr = coordinates[ids[l]].second;
            for(int i = l; i < r; ++i){
                const auto [x, y] = coordinates[ids[i]];
                points[i].x = x;
                points[i].y = y;
                points[i].leaf = v;
                point_by_id[ids[i]] = i;
                node.xl = std::min(node.xl, x);
                node.xr = std::max(node.xr, x);
                node.yl = std::min(node.yl, y);
                node.yr = std::max(node.yr, y);
            }
            return v;
        }

        const int mid = l + (r - l) / 2;
        std::nth_element(ids.begin() + l, ids.begin() + mid, ids.begin() + r, [&](int a, int b){
            const auto& [ax, ay] = coordinates[a];
            const auto& [bx, by] = coordinates[b];
            if(split_by_y) return std::pair(ay, ax) < std::pair(by, bx);
            return coordinates[a] < coordinates[b];
        });
        const int left = build(coordinates, ids, l, mid, !split_by_y, v);
        const int right = build(coordinates, ids, mid, r, !split_by_y, v);
        auto& node = nodes[v];
        node.links = {left, right};
        node.xl = std::min(nodes[left].xl, nodes[right].xl);
        node.xr = std::max(nodes[left].xr, nodes[right].xr);
        node.yl = std::min(nodes[left].yl, nodes[right].yl);
        node.yr = std::max(nodes[left].yr, nodes[right].yr);
        return v;
    }

    void pull(int v){
        auto& node = nodes[v];
        const auto [left, right] = node.links;
        if(!node.leaf){
            node.count = nodes[left].count + nodes[right].count;
            node.sum = nodes[left].sum + nodes[right].sum;
        }else{
            node.count = 0;
            node.sum = T{};
            for(int i = left; i < right; ++i){
                if(points[i].active){
                    ++node.count;
                    node.sum += points[i].value;
                }
            }
        }
    }

    static T map_sum(const T& a, const T& b, const T& sum, int count){
        if constexpr(modular){
            return common_monoid_internal::affine_sum_mapping(MonoidAffine<T>{a, b}, sum, count);
        }else{
            return a * sum + b * T(count);
        }
    }

    static T map_point(const T& a, const T& b, const T& value){
        if constexpr(modular) return map_sum(a, b, value, 1);
        else return a * value + b;
    }

    void apply(int v, const T& a, const T& b){
        auto& node = nodes[v];
        if(node.count == 0) return;
        node.sum = map_sum(a, b, node.sum, node.count);
        if(node.has_action){
            node.multiplier = a * node.multiplier;
            node.addend = map_point(a, b, node.addend);
        }else{
            node.multiplier = a;
            node.addend = b;
            node.has_action = true;
        }
    }

    void push(int v){
        auto& node = nodes[v];
        if(!node.has_action) return;
        const auto [left, right] = node.links;
        if(!node.leaf){
            apply(left, node.multiplier, node.addend);
            apply(right, node.multiplier, node.addend);
        }else{
            for(int i = left; i < right; ++i){
                auto& point = points[i];
                if(point.active) point.value = map_point(node.multiplier, node.addend, point.value);
            }
        }
        node.has_action = false;
    }

    static bool outside(const Node& n, coordinate_type l, coordinate_type d, coordinate_type r, coordinate_type u){
        return n.xr < l || r <= n.xl || n.yr < d || u <= n.yl;
    }
    static bool inside(const Node& n, coordinate_type l, coordinate_type d, coordinate_type r, coordinate_type u){
        return l <= n.xl && n.xr < r && d <= n.yl && n.yr < u;
    }
    static bool inside(const Point& p, coordinate_type l, coordinate_type d, coordinate_type r, coordinate_type u){
        return l <= p.x && p.x < r && d <= p.y && p.y < u;
    }

    void affine(int v, coordinate_type l, coordinate_type d, coordinate_type r, coordinate_type u, const T& a, const T& b){
        const auto& node = nodes[v];
        if(node.count == 0 || outside(node, l, d, r, u)) return;
        if(inside(node, l, d, r, u)){
            apply(v, a, b);
            return;
        }
        push(v);
        const auto [left, right] = node.links;
        if(!node.leaf){
            affine(left, l, d, r, u, a, b);
            affine(right, l, d, r, u, a, b);
        }else{
            for(int i = left; i < right; ++i){
                auto& point = points[i];
                if(point.active && inside(point, l, d, r, u)) point.value = map_point(a, b, point.value);
            }
        }
        pull(v);
    }

    Aggregate sum(int v, coordinate_type l, coordinate_type d, coordinate_type r, coordinate_type u) const{
        const auto& node = nodes[v];
        if(node.count == 0 || outside(node, l, d, r, u)) return {};
        if(inside(node, l, d, r, u)) return {node.sum, node.count};

        Aggregate result;
        const auto [left, right] = node.links;
        if(!node.leaf){
            result = sum(left, l, d, r, u);
            const auto other = sum(right, l, d, r, u);
            result.sum += other.sum;
            result.count += other.count;
        }else{
            for(int i = left; i < right; ++i){
                const auto& point = points[i];
                if(point.active && inside(point, l, d, r, u)){
                    result.sum += point.value;
                    ++result.count;
                }
            }
        }
        if(node.has_action && result.count != 0){
            result.sum = map_sum(node.multiplier, node.addend, result.sum, result.count);
        }
        return result;
    }

    void check_rectangle(coordinate_type l, coordinate_type d, coordinate_type r, coordinate_type u) const{
        if(l > r || d > u) throw std::invalid_argument("indexed rectangle bounds");
    }
    int point_index(int id) const{
        if(id < 0 || id >= size()) throw std::out_of_range("indexed rectangle point");
        return point_by_id[id];
    }
    void set_point(int index, const T& value, bool active){
        std::array<int, std::numeric_limits<int>::digits> path;
        int length = 0;
        auto& point = points[index];
        for(int v = point.leaf; v != -1; v = nodes[v].parent) path[length++] = v;
        for(int i = length; i > 0; --i) push(path[i - 1]);
        if constexpr(modular){
            const T difference = (active ? value : T{}) - (point.active ? point.value : T{});
            const int count_change = static_cast<int>(active) - static_cast<int>(point.active);
            for(int i = 0; i < length; ++i){
                auto& node = nodes[path[i]];
                node.sum += difference;
                node.count += count_change;
            }
        }
        point.active = active;
        point.value = value;
        if constexpr(!modular){
            for(int i = 0; i < length; ++i) pull(path[i]);
        }
    }

public:
    explicit OfflineIndexedRectangleAffineSum(const std::vector<std::pair<coordinate_type, coordinate_type>>& coordinates){
        const int count = cpplib_detail::checked_int_size(coordinates.size());
        points.resize(count);
        point_by_id.resize(count);
        std::vector<int> ids(count);
        std::iota(ids.begin(), ids.end(), 0);
        // A split creates children of at least half a leaf's capacity.
        if(count > 0) nodes.reserve(std::max(1, 2 * (count / (leaf_capacity / 2)) - 1));
        root = build(coordinates, ids, 0, count, false, -1);
    }

    int size() const{ return static_cast<int>(points.size()); }
    // Activate a registered point, or replace an already active point's weight.
    void point_set(int id, const T& value){
        set_point(point_index(id), value, true);
    }
    bool point_erase(int id){
        const int index = point_index(id);
        if(!points[index].active) return false;
        set_point(index, T{}, false);
        return true;
    }
    void rectangle_affine(coordinate_type l, coordinate_type d, coordinate_type r, coordinate_type u, const T& a, const T& b){
        check_rectangle(l, d, r, u);
        if(root == -1 || l == r || d == u) return;
        affine(root, l, d, r, u, a, b);
    }
    T rectangle_sum(coordinate_type l, coordinate_type d, coordinate_type r, coordinate_type u){
        check_rectangle(l, d, r, u);
        if(root == -1 || l == r || d == u) return T{};
        return sum(root, l, d, r, u).sum;
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_SPATIAL_OFFLINE_INDEXED_RECTANGLE_AFFINE_SUM_HPP_INCLUDED
