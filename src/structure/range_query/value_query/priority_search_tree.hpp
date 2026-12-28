#ifndef CPPLIB_SRC_STRUCTURE_RANGE_QUERY_VALUE_QUERY_PRIORITY_SEARCH_TREE_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_RANGE_QUERY_VALUE_QUERY_PRIORITY_SEARCH_TREE_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

template<class Coordinate, class Payload = int>
class PrioritySearchTree{
public:
    struct Point{
        Coordinate x;
        Coordinate y;
        Payload payload;
    };

private:
    struct Node{
        Point point;
        Coordinate minimum_x;
        Coordinate maximum_x;
        int end;
    };

    std::vector<Node> nodes_;

    void build(
        const std::vector<Point>& points,
        std::vector<unsigned char>& used,
        std::size_t left,
        std::size_t right
    ){
        // 同じ深さの区間は互いに素で、走査は各段で合計 O(N)。
        // 同じ y なら x 順の配列で先に現れる点を選ぶ。
        int point_index = -1;
        for(std::size_t i = left; i < right; ++i){
            if(used[i]) continue;
            if(point_index == -1
                || points[i].y < points[static_cast<std::size_t>(point_index)].y){
                point_index = static_cast<int>(i);
            }
        }
        if(point_index == -1) return;

        const std::size_t middle = left + (right - left) / 2;
        const Point& root = points[static_cast<std::size_t>(point_index)];
        used[static_cast<std::size_t>(point_index)] = 1;

        // 祖先で選んだ点も含めた区間の両端で、部分木の x を囲む。
        const auto node = nodes_.size();
        nodes_.push_back({root, points[left].x, points[right - 1].x, 0});
        build(points, used, left, middle);
        build(points, used, middle, right);
        nodes_[node].end = static_cast<int>(nodes_.size());
    }

public:
    PrioritySearchTree() = default;

    explicit PrioritySearchTree(std::vector<Point> points){
        if(points.size()
            > static_cast<std::size_t>(std::numeric_limits<int>::max())){
            throw std::length_error(
                "PrioritySearchTree: too many points"
            );
        }
        nodes_.reserve(points.size());
        std::sort(
            points.begin(), points.end(),
            [](const Point& first, const Point& second){
                return first.x < second.x;
            }
        );
        std::vector<unsigned char> used(points.size());
        build(points, used, 0, points.size());
    }

    int size() const noexcept{
        return static_cast<int>(nodes_.size());
    }

    std::vector<Payload> report(
        const Coordinate& lower_x,
        const Coordinate& upper_x,
        const Coordinate& upper_y
    ) const{
        if(upper_x < lower_x){
            throw std::invalid_argument(
                "PrioritySearchTree: invalid range"
            );
        }
        if(!(lower_x < upper_x)) return {};
        std::vector<Payload> answer;
        // 各部分木は先行順で連続している。範囲外なら末尾の次まで飛ばす。
        for(int i = 0; i < size(); ){
            const Node& node = nodes_[static_cast<std::size_t>(i)];
            if(!(node.point.y < upper_y) || node.maximum_x < lower_x
                || !(node.minimum_x < upper_x)){
                i = node.end;
                continue;
            }
            ++i;
            if(!(node.point.x < lower_x) && node.point.x < upper_x){
                answer.push_back(node.point.payload);
                if(node.minimum_x < lower_x || !(node.maximum_x < upper_x)) continue;
                // x の範囲に収まった部分木は y だけで判定できる。
                while(i < node.end){
                    const Node& child = nodes_[static_cast<std::size_t>(i)];
                    if(child.point.y < upper_y){
                        answer.push_back(child.point.payload);
                        ++i;
                    }else{
                        i = child.end;
                    }
                }
            }
        }
        return answer;
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_RANGE_QUERY_VALUE_QUERY_PRIORITY_SEARCH_TREE_HPP_INCLUDED
