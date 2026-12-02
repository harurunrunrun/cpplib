#ifndef CPPLIB_SRC_ALGORITHM_RANGE_OFFLINE_QUERY_OFFLINE_3D_DOMINANCE_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_RANGE_OFFLINE_QUERY_OFFLINE_3D_DOMINANCE_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <tuple>
#include <vector>

struct DominancePoint3D{
    long long x, y, z;
};

inline std::vector<long long> offline_3d_dominance(const std::vector<DominancePoint3D>& points){
    if(points.empty()) return {};
    if(points.size() > std::numeric_limits<int>::max()) throw std::length_error("3D dominance input size");
    struct Node{ long long y; int z; int group; };
    const int n = static_cast<int>(points.size());
    std::vector<long long> zs;
    zs.reserve(n);
    for(const auto& point: points) zs.push_back(point.z);
    std::sort(zs.begin(), zs.end());
    zs.erase(std::unique(zs.begin(), zs.end()), zs.end());

    const auto coordinates = [](const DominancePoint3D& point){
        return std::tie(point.x, point.y, point.z);
    };
    std::vector<Node> nodes;
    nodes.reserve(n);
    std::vector<int> group_of(n), weight;
    weight.reserve(n);
    {
        std::vector<int> order(n);
        std::iota(order.begin(), order.end(), 0);
        std::sort(order.begin(), order.end(), [&](int a, int b){
            return coordinates(points[a]) < coordinates(points[b]);
        });
        for(int i = 0; i < n; ++i){
            const int index = order[i];
            const auto& point = points[index];
            if(i == 0 || coordinates(point) != coordinates(points[order[i - 1]])){
                const int z = static_cast<int>(std::lower_bound(zs.begin(), zs.end(), point.z) - zs.begin()) + 1;
                nodes.push_back({point.y, z, static_cast<int>(weight.size())});
                weight.push_back(0);
            }
            ++weight.back();
            group_of[index] = static_cast<int>(weight.size()) - 1;
        }
    }

    std::vector<int> dominated(weight.size());
    for(std::size_t group = 0; group < weight.size(); ++group) dominated[group] = weight[group] - 1;
    std::vector<int> bit(zs.size() + 1);
    const auto add = [&](std::size_t position, int value){
        for(; position < bit.size(); position += position & -position) bit[position] += value;
    };
    const auto sum = [&](int position){
        int result = 0;
        for(; position > 0; position -= position & -position) result += bit[position];
        return result;
    };
    const auto by_y = [](const Node& a, const Node& b){ return a.y < b.y; };
    const auto solve = [&](auto&& self, Node* source, Node* destination, int left, int right) -> void {
        if(right - left <= 16){
            for(int j = left; j < right; ++j){
                const auto& current = source[j];
                int subtotal = 0;
                for(int i = left; i < j; ++i){
                    if(source[i].y <= current.y && source[i].z <= current.z) subtotal += weight[source[i].group];
                }
                dominated[current.group] += subtotal;
            }
            std::copy(source + left, source + right, destination + left);
            std::sort(destination + left, destination + right, by_y);
            return;
        }
        const int middle = left + (right - left) / 2;
        self(self, destination, source, left, middle);
        self(self, destination, source, middle, right);
        int i = left, output = left;
        for(int j = middle; j < right; ++j){
            while(i < middle && source[i].y <= source[j].y){
                add(source[i].z, weight[source[i].group]);
                destination[output++] = source[i++];
            }
            dominated[source[j].group] += sum(source[j].z);
            destination[output++] = source[j];
        }
        for(int p = left; p < i; ++p) add(source[p].z, -weight[source[p].group]);
        std::copy(source + i, source + middle, destination + output);
    };
    if(std::is_sorted(nodes.begin(), nodes.end(), by_y)){
        for(const auto& node: nodes){
            dominated[node.group] += sum(node.z);
            add(node.z, weight[node.group]);
        }
    }else{
        auto buffer = nodes;
        solve(solve, buffer.data(), nodes.data(), 0, static_cast<int>(nodes.size()));
    }
    std::vector<long long> answer(n);
    for(int i = 0; i < n; ++i) answer[i] = dominated[group_of[i]];
    return answer;
}

#endif  // CPPLIB_SRC_ALGORITHM_RANGE_OFFLINE_QUERY_OFFLINE_3D_DOMINANCE_HPP_INCLUDED
