#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_COMPONENTS_SPARSE_GRID_CONNECTED_COMPONENTS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_COMPONENTS_SPARSE_GRID_CONNECTED_COMPONENTS_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

struct SparseGridConnectedComponents{
    struct Rectangle{
        int top, bottom;
        int left, right;
        std::size_t component_id;
    };

    std::vector<Rectangle> rectangles;
    std::vector<long long> component_sizes;

    SparseGridConnectedComponents(
        int height, int width, std::vector<std::pair<int, int>> obstacles
    ){
        if(height <= 0 || width <= 0)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: range violation (SparseGridConnectedComponents dimensions)."
            );
        }
        for(const auto& [row, column]: obstacles){
            if(row < 0 || height <= row || column < 0 || width <= column)[[unlikely]]{
                throw std::runtime_error(
                    "library assertion fault: range violation (SparseGridConnectedComponents obstacle)."
                );
            }
        }
        std::sort(obstacles.begin(), obstacles.end());
        obstacles.erase(std::unique(obstacles.begin(), obstacles.end()), obstacles.end());

        const std::size_t unassigned = std::numeric_limits<std::size_t>::max();
        std::vector<std::size_t> band_offsets = {0};
        auto add_clear_band = [&](int top, int bottom){
            if(top == bottom) return;
            rectangles.push_back({top, bottom, 0, width, unassigned});
            band_offsets.push_back(rectangles.size());
        };

        int top = 0;
        std::size_t obstacle = 0;
        while(obstacle < obstacles.size()){
            const int row = obstacles[obstacle].first;
            add_clear_band(top, row);
            int left = 0;
            do{
                const int column = obstacles[obstacle].second;
                if(left < column){
                    rectangles.push_back({row, row + 1, left, column, unassigned});
                }
                left = column + 1;
                ++obstacle;
            }while(obstacle < obstacles.size() && obstacles[obstacle].first == row);
            if(left < width){
                rectangles.push_back({row, row + 1, left, width, unassigned});
            }
            // Keep an empty band for a fully blocked row.
            band_offsets.push_back(rectangles.size());
            top = row + 1;
        }
        add_clear_band(top, height);

        std::vector<std::ptrdiff_t> parent_or_size(rectangles.size(), -1);
        const auto leader = [&](std::size_t vertex){
            while(parent_or_size[vertex] >= 0){
                const auto parent = static_cast<std::size_t>(parent_or_size[vertex]);
                if(parent_or_size[parent] >= 0) parent_or_size[vertex] = parent_or_size[parent];
                vertex = parent;
            }
            return vertex;
        };
        const auto merge = [&](std::size_t left, std::size_t right){
            left = leader(left);
            right = leader(right);
            if(left == right) return;
            if(parent_or_size[left] > parent_or_size[right]) std::swap(left, right);
            parent_or_size[left] += parent_or_size[right];
            parent_or_size[right] = static_cast<std::ptrdiff_t>(left);
        };
        for(std::size_t band = 1; band + 1 < band_offsets.size(); ++band){
            std::size_t upper = band_offsets[band - 1];
            std::size_t lower = band_offsets[band];
            while(upper < band_offsets[band] && lower < band_offsets[band + 1]){
                const auto& a = rectangles[upper];
                const auto& b = rectangles[lower];
                if(std::max(a.left, b.left) < std::min(a.right, b.right)){
                    merge(upper, lower);
                }
                if(a.right <= b.right) ++upper;
                if(b.right <= a.right) ++lower;
            }
        }

        for(std::size_t i = 0; i < rectangles.size(); ++i){
            auto& id = rectangles[leader(i)].component_id;
            if(id == unassigned){
                id = component_sizes.size();
                component_sizes.push_back(0);
            }
            auto& rectangle = rectangles[i];
            rectangle.component_id = id;
            component_sizes[id] += static_cast<long long>(rectangle.bottom - rectangle.top) *
                                   (rectangle.right - rectangle.left);
        }
    }

    long long component_size_at(int row, int col) const{
        auto it = std::upper_bound(
            rectangles.begin(), rectangles.end(), std::pair{row, col},
            [](const auto& cell, const Rectangle& rectangle){
                return cell < std::pair{rectangle.top, rectangle.left};
            }
        );
        if(it == rectangles.begin()) return 0;
        --it;
        if(row >= it->bottom || col < it->left || col >= it->right) return 0;
        return component_sizes[it->component_id];
    }
};

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_COMPONENTS_SPARSE_GRID_CONNECTED_COMPONENTS_HPP_INCLUDED
