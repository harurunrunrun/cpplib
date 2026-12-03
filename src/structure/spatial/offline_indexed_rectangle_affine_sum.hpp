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

// Coordinates of every point are registered before construction. Point IDs are
// independent even at equal coordinates; inactive points ignore past actions.
template<class T>
class OfflineIndexedRectangleAffineSum{
public:
    using coordinate_type = std::int64_t;
private:
    struct Node{
        coordinate_type xl, xr, yl, yr;
        int left = -1, right = -1, parent = -1, count = 0;
        T sum{};
        coordinate_type x, y;
        T value{}, multiplier{}, addend{};
        bool active = false;
        bool has_action = false;
    };
    std::vector<Node> nodes;
    std::vector<int> node_by_id;
    int root = -1;
    int build(
        const std::vector<std::pair<coordinate_type, coordinate_type>>& coordinates,
        std::vector<int>& ids, int l, int r, bool split_by_y, int parent
    ){
        if(l == r) return -1;
        const int mid = l + (r - l) / 2;
        if(split_by_y){
            std::nth_element(ids.begin() + l, ids.begin() + mid, ids.begin() + r, [&](int a, int b){
                const auto& [ax, ay] = coordinates[a];
                const auto& [bx, by] = coordinates[b];
                return std::pair(ay, ax) < std::pair(by, bx);
            });
        }else{
            std::nth_element(ids.begin() + l, ids.begin() + mid, ids.begin() + r,
                [&](int a, int b){ return coordinates[a] < coordinates[b]; });
        }
        // 前順で配置し、各部分木を連続領域に置く。
        const int v = static_cast<int>(nodes.size());
        const int id = ids[mid];
        node_by_id[id] = v;
        nodes.emplace_back();
        auto& n = nodes[v];
        n.parent = parent;
        n.x = n.xl = n.xr = coordinates[id].first;
        n.y = n.yl = n.yr = coordinates[id].second;
        n.left = build(coordinates, ids, l, mid, !split_by_y, v);
        n.right = build(coordinates, ids, mid + 1, r, !split_by_y, v);
        for(int c: {n.left, n.right}) if(c != -1){
            n.xl = std::min(n.xl, nodes[c].xl); n.xr = std::max(n.xr, nodes[c].xr);
            n.yl = std::min(n.yl, nodes[c].yl); n.yr = std::max(n.yr, nodes[c].yr);
        }
        return v;
    }
    void pull(int v){
        auto& n = nodes[v]; n.count = n.active; n.sum = n.active ? n.value : T{};
        for(int c: {n.left, n.right}) if(c != -1){ n.count += nodes[c].count; n.sum += nodes[c].sum; }
    }
    void apply(int v, const T& a, const T& b){
        if(v == -1 || nodes[v].count == 0) return;
        auto& n = nodes[v];
        if(n.active) n.value = a * n.value + b;
        n.sum = a * n.sum + b * T(n.count);
        if(n.has_action){
            n.multiplier = a * n.multiplier;
            n.addend = a * n.addend + b;
        }else{
            n.multiplier = a;
            n.addend = b;
            n.has_action = true;
        }
    }
    void push(int v){
        auto& n = nodes[v];
        if(!n.has_action) return;
        apply(n.left, n.multiplier, n.addend); apply(n.right, n.multiplier, n.addend);
        n.has_action = false;
    }
    static bool outside(const Node& n, coordinate_type l, coordinate_type d, coordinate_type r, coordinate_type u){
        return n.xr < l || r <= n.xl || n.yr < d || u <= n.yl;
    }
    static bool inside(const Node& n, coordinate_type l, coordinate_type d, coordinate_type r, coordinate_type u){
        return l <= n.xl && n.xr < r && d <= n.yl && n.yr < u;
    }
    void affine(int v, coordinate_type l, coordinate_type d, coordinate_type r, coordinate_type u, const T& a, const T& b){
        if(v == -1 || nodes[v].count == 0 || outside(nodes[v], l, d, r, u)) return;
        if(inside(nodes[v], l, d, r, u)){ apply(v, a, b); return; }
        push(v); auto& n = nodes[v];
        if(n.active && l <= n.x && n.x < r && d <= n.y && n.y < u) n.value = a * n.value + b;
        affine(n.left, l, d, r, u, a, b); affine(n.right, l, d, r, u, a, b); pull(v);
    }
    struct Aggregate{
        T sum{};
        int count = 0;
    };
    Aggregate sum(int v, coordinate_type l, coordinate_type d, coordinate_type r, coordinate_type u) const{
        if(v == -1) return {};
        const auto& n = nodes[v];
        if(n.count == 0 || outside(n, l, d, r, u)) return {};
        if(inside(n, l, d, r, u)) return {n.sum, n.count};
        auto result = sum(n.left, l, d, r, u);
        const auto right = sum(n.right, l, d, r, u);
        result.sum += right.sum;
        result.count += right.count;
        // This node's value already includes its pending action. Its children do not.
        if(n.has_action && result.count != 0){
            result.sum = n.multiplier * result.sum + n.addend * T(result.count);
        }
        if(n.active && l <= n.x && n.x < r && d <= n.y && n.y < u){
            result.sum += n.value;
            ++result.count;
        }
        return result;
    }
    void check_rectangle(coordinate_type l, coordinate_type d, coordinate_type r, coordinate_type u) const{
        if(l > r || d > u) throw std::invalid_argument("indexed rectangle bounds");
    }
    int node_index(int id) const{
        if(id < 0 || id >= size()) throw std::out_of_range("indexed rectangle point");
        return node_by_id[id];
    }
    void set_point(int vertex, const T& value, bool active){
        // 中央で分割するため、根までの頂点数は整数のビット幅以下。
        std::array<int, std::numeric_limits<int>::digits> path;
        int length = 0;
        for(int v = vertex; v != -1; v = nodes[v].parent) path[length++] = v;
        for(int i = length; i > 0; --i) push(path[i - 1]);
        nodes[vertex].active = active;
        nodes[vertex].value = value;
        for(int i = 0; i < length; ++i) pull(path[i]);
    }
public:
    explicit OfflineIndexedRectangleAffineSum(const std::vector<std::pair<coordinate_type, coordinate_type>>& coordinates){
        const int count = cpplib_detail::checked_int_size(coordinates.size());
        nodes.reserve(count);
        node_by_id.resize(count);
        std::vector<int> ids(count);
        std::iota(ids.begin(), ids.end(), 0);
        root = build(coordinates, ids, 0, count, false, -1);
    }
    int size() const{ return static_cast<int>(nodes.size()); }
    // Activate a registered point, or replace an already active point's weight.
    void point_set(int id, const T& value){
        set_point(node_index(id), value, true);
    }
    bool point_erase(int id){
        const int v = node_index(id);
        if(!nodes[v].active) return false;
        set_point(v, T{}, false);
        return true;
    }
    void rectangle_affine(coordinate_type l, coordinate_type d, coordinate_type r, coordinate_type u, const T& a, const T& b){
        check_rectangle(l, d, r, u);
        if(l == r || d == u) return;
        affine(root, l, d, r, u, a, b);
    }
    T rectangle_sum(coordinate_type l, coordinate_type d, coordinate_type r, coordinate_type u){
        check_rectangle(l, d, r, u);
        if(l == r || d == u) return T{};
        return sum(root, l, d, r, u).sum;
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_SPATIAL_OFFLINE_INDEXED_RECTANGLE_AFFINE_SUM_HPP_INCLUDED
