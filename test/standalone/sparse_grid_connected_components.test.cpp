// competitive-verifier: STANDALONE

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <iostream>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../../src/algorithm/graph/connectivity/components/sparse_grid_connected_components.hpp"

void check_partition(int height, int width, unsigned mask){
    const int cell_count = height * width;
    const auto blocked = [mask](int cell){ return (mask >> cell & 1U) != 0; };
    std::vector<std::pair<int, int>> obstacles;
    for(int cell = 0; cell < cell_count; ++cell){
        if(blocked(cell)) obstacles.emplace_back(cell / width, cell % width);
    }
    const SparseGridConnectedComponents result(height, width, obstacles);

    std::vector<int> expected(cell_count, -1);
    std::vector<long long> expected_sizes;
    int component_count = 0;
    for(int start = 0; start < cell_count; ++start){
        if(blocked(start) || expected[start] != -1) continue;
        std::vector<int> queue{start};
        expected[start] = component_count;
        for(std::size_t head = 0; head < queue.size(); ++head){
            const int cell = queue[head];
            const int row = cell / width;
            const int col = cell % width;
            const std::pair<int, int> neighbors[] = {
                {row - 1, col}, {row + 1, col}, {row, col - 1}, {row, col + 1}
            };
            for(const auto& [next_row, next_col] : neighbors){
                if(next_row < 0 || height <= next_row || next_col < 0 || width <= next_col){
                    continue;
                }
                const int next = next_row * width + next_col;
                if(blocked(next) || expected[next] != -1) continue;
                expected[next] = component_count;
                queue.push_back(next);
            }
        }
        expected_sizes.push_back(static_cast<long long>(queue.size()));
        ++component_count;
    }

    const std::size_t unassigned = result.component_sizes.size();
    std::vector<std::size_t> actual(cell_count, unassigned);
    std::vector<long long> sizes(unassigned, 0);
    for(const auto& rect : result.rectangles){
        assert(0 <= rect.top && rect.top < rect.bottom && rect.bottom <= height);
        assert(0 <= rect.left && rect.left < rect.right && rect.right <= width);
        assert(rect.component_id < unassigned);
        for(int row = rect.top; row < rect.bottom; ++row){
            for(int col = rect.left; col < rect.right; ++col){
                const int cell = row * width + col;
                assert(!blocked(cell) && actual[cell] == unassigned);
                actual[cell] = rect.component_id;
                ++sizes[rect.component_id];
            }
        }
    }
    assert(unassigned == static_cast<std::size_t>(component_count));
    assert(sizes == result.component_sizes);
    for(int cell = 0; cell < cell_count; ++cell){
        const long long area = blocked(cell) ? 0 : expected_sizes[expected[cell]];
        assert(result.component_size_at(cell / width, cell % width) == area);
        if(blocked(cell)) continue;
        assert(actual[cell] != unassigned);
        for(int other = 0; other < cell; ++other){
            if(blocked(other)) continue;
            assert((actual[cell] == actual[other]) == (expected[cell] == expected[other]));
        }
    }
}

void test_small_grids(){
    for(int height = 1; height <= 4; ++height){
        for(int width = 1; width <= 4; ++width){
            for(unsigned mask = 0; mask < (1U << (height * width)); ++mask){
                check_partition(height, width, mask);
            }
        }
    }
}

void test_large_grid(){
    constexpr int dimension = 1'000'000'000;
    constexpr long long area = 1LL * dimension * dimension;
    const SparseGridConnectedComponents empty(dimension, dimension, {});
    assert(empty.component_sizes == std::vector<long long>{area});
    assert(empty.rectangles.size() == 1);
    assert(empty.component_size_at(0, 0) == area);
    assert(empty.component_size_at(dimension - 1, dimension - 1) == area);
    assert(empty.component_size_at(-1, 0) == 0);
    assert(empty.component_size_at(0, -1) == 0);
    assert(empty.component_size_at(dimension, 0) == 0);
    assert(empty.component_size_at(0, dimension) == 0);

    std::vector<std::pair<int, int>> obstacles;
    constexpr int obstacle_count = 100'000;
    obstacles.reserve(obstacle_count);
    for(int i = obstacle_count - 1; i >= 0; --i) obstacles.emplace_back(2 * i + 1, 1);
    const SparseGridConnectedComponents sparse(dimension, dimension, std::move(obstacles));
    assert(sparse.component_sizes == std::vector<long long>{area - obstacle_count});
    assert(sparse.rectangles.size() <= 3 * obstacle_count + 1);
    assert(sparse.component_size_at(1, 0) == area - obstacle_count);
    assert(sparse.component_size_at(1, 1) == 0);
    assert(sparse.component_size_at(1, 2) == area - obstacle_count);
    assert(sparse.component_size_at(2 * obstacle_count - 1, 1) == 0);
    assert(sparse.component_size_at(dimension / 2, 1) == area - obstacle_count);

    constexpr int blocked_row = dimension / 2;
    const SparseGridConnectedComponents split(dimension, 2, {{blocked_row, 0}, {blocked_row, 1}});
    assert(split.component_size_at(blocked_row - 1, 1) == dimension);
    assert(split.component_size_at(blocked_row, 1) == 0);
    assert(split.component_size_at(blocked_row + 1, 1) == dimension - 2);
}

void test_invalid_input(){
    const auto expect_invalid = [](int height, int width,
                                   std::vector<std::pair<int, int>> obstacles){
        bool thrown = false;
        try{
            (void)SparseGridConnectedComponents(height, width, std::move(obstacles));
        }catch(const std::runtime_error&){
            thrown = true;
        }
        assert(thrown);
    };
    expect_invalid(0, 1, {});
    expect_invalid(1, -1, {});
    expect_invalid(2, 3, {{-1, 0}});
    expect_invalid(2, 3, {{0, -1}});
    expect_invalid(2, 3, {{2, 0}});
    expect_invalid(2, 3, {{0, 3}});
}

int main(){
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int height, width, obstacle_count;
    if(!(std::cin >> height >> width >> obstacle_count)){
        test_small_grids();
        test_large_grid();
        test_invalid_input();
        return 0;
    }
    std::vector<std::pair<int, int>> obstacles(obstacle_count);
    for(auto& [row, col] : obstacles) std::cin >> row >> col;
    SparseGridConnectedComponents result(height, width, std::move(obstacles));
    auto& sizes = result.component_sizes;
    std::sort(sizes.begin(), sizes.end());
    std::cout << sizes.size() << '\n';
    for(const auto size : sizes) std::cout << size << '\n';
}
