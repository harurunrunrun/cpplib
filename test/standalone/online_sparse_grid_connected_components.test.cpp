// competitive-verifier: STANDALONE

#include <cassert>
#include <cstddef>
#include <iostream>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../../src/algorithm/graph/connectivity/components/online_sparse_grid_connected_components.hpp"

template<class Action>
void expect_error(Action action){
    bool thrown = false;
    try{
        action();
    }catch(const std::runtime_error&){
        thrown = true;
    }
    assert(thrown);
}

void check_sizes(const OnlineSparseGridConnectedComponents& grid, int height, int width,
                 const std::vector<bool>& blocked){
    const int cells = height * width;
    std::vector<bool> seen = blocked;
    std::vector<int> queue;
    for(int start = 0; start < cells; ++start){
        if(blocked[start]) assert(grid.component_size_at(start / width, start % width) == 0);
        if(seen[start]) continue;
        queue.clear();
        queue.push_back(start);
        seen[start] = true;
        for(std::size_t head = 0; head < queue.size(); ++head){
            const int row = queue[head] / width;
            const int col = queue[head] % width;
            const std::pair<int, int> neighbors[] = {
                {row - 1, col}, {row + 1, col}, {row, col - 1}, {row, col + 1}
            };
            for(const auto& [next_row, next_col]: neighbors){
                if(next_row < 0 || height <= next_row || next_col < 0 || width <= next_col){
                    continue;
                }
                const int next = next_row * width + next_col;
                if(seen[next]) continue;
                seen[next] = true;
                queue.push_back(next);
            }
        }
        for(int cell: queue){
            assert(grid.component_size_at(cell / width, cell % width) ==
                   static_cast<long long>(queue.size()));
        }
    }
}

void test_random(){
    std::mt19937 rng(17230931);
    for(int height = 1; height <= 7; ++height){
        for(int width = 1; width <= 7; ++width){
            const int cells = height * width;
            for(int capacity: {1, (cells + 1) / 2, cells}){
                std::vector<bool> blocked(cells, false);
                std::vector<std::pair<int, int>> obstacles;
                int count = 0;
                for(int cell = cells - 1; cell >= 0 && count < capacity; --cell){
                    if(rng() % 3 != 0) continue;
                    obstacles.emplace_back(cell / width, cell % width);
                    blocked[cell] = true;
                    ++count;
                }
                OnlineSparseGridConnectedComponents grid(height, width, capacity, obstacles);
                check_sizes(grid, height, width, blocked);
                for(int step = 0; step < 250; ++step){
                    const int cell = static_cast<int>(rng() % cells);
                    const int row = cell / width;
                    const int col = cell % width;
                    if(rng() % 2 == 0){
                        if(blocked[cell]){
                            assert(!grid.add_obstacle(row, col));
                        }else if(count == capacity){
                            expect_error([&]{ grid.add_obstacle(row, col); });
                        }else{
                            assert(grid.add_obstacle(row, col));
                            blocked[cell] = true;
                            ++count;
                        }
                    }else{
                        assert(grid.erase_obstacle(row, col) == blocked[cell]);
                        if(blocked[cell]) --count;
                        blocked[cell] = false;
                    }
                    check_sizes(grid, height, width, blocked);
                }
            }
        }
    }
}

void test_edge_cases(){
    expect_error([]{ OnlineSparseGridConnectedComponents grid(0, 1, 0); });
    expect_error([]{ OnlineSparseGridConnectedComponents grid(1, -1, 0); });
    expect_error([]{ OnlineSparseGridConnectedComponents grid(1, 1, -1); });
    expect_error([]{ OnlineSparseGridConnectedComponents grid(1, 1, 1, {{1, 0}}); });
    expect_error([]{ OnlineSparseGridConnectedComponents grid(1, 2, 1, {{0, 0}, {0, 1}}); });

    OnlineSparseGridConnectedComponents empty(1, 1, 0);
    expect_error([&]{ empty.add_obstacle(0, 0); });
    assert(!empty.erase_obstacle(0, 0));
    assert(empty.component_size_at(0, 0) == 1);

    OnlineSparseGridConnectedComponents single(1, 1, 1, {{0, 0}, {0, 0}});
    assert(single.component_size_at(0, 0) == 0);
    assert(!single.add_obstacle(0, 0));
    assert(single.erase_obstacle(0, 0));
    for(const auto& [row, col]: {std::pair{-1, 0}, {0, -1}, {1, 0}, {0, 1}}){
        assert(single.component_size_at(row, col) == 0);
        expect_error([&]{ single.add_obstacle(row, col); });
        expect_error([&]{ single.erase_obstacle(row, col); });
    }
    assert(single.component_size_at(0, 0) == 1);
}

void test_large_grid(){
    constexpr int dimension = 1'000'000'000;
    constexpr long long area = 1LL * dimension * dimension;
    OnlineSparseGridConnectedComponents grid(dimension, dimension, 1);
    assert(grid.component_size_at(dimension - 1, dimension - 1) == area);
    for(int i = 0; i < 100; ++i){
        const int row = i * 1'000'000;
        assert(grid.add_obstacle(row, row));
        assert(grid.component_size_at(row, row) == 0);
        assert(grid.component_size_at(dimension - 1, dimension - 1) == area - 1);
        assert(grid.erase_obstacle(row, row));
        assert(grid.component_size_at(row, row) == area);
    }

    constexpr int middle = dimension / 2;
    OnlineSparseGridConnectedComponents split(dimension, 2, 2);
    assert(split.add_obstacle(middle, 1));
    assert(split.component_size_at(0, 0) == 2LL * dimension - 1);
    assert(split.add_obstacle(middle, 0));
    assert(split.component_size_at(0, 0) == dimension);
    assert(split.component_size_at(dimension - 1, 1) == dimension - 2);
    assert(split.erase_obstacle(middle, 1));
    assert(split.component_size_at(middle, 1) == 2LL * dimension - 1);

    OnlineSparseGridConnectedComponents wide(1, dimension, 1);
    assert(wide.add_obstacle(0, middle));
    assert(wide.component_size_at(0, 0) == middle);
    assert(wide.component_size_at(0, dimension - 1) == middle - 1);
    assert(wide.erase_obstacle(0, middle));
    assert(wide.component_size_at(0, middle) == dimension);
}

int main(){
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int height, width, capacity, obstacle_count, operation_count;
    if(!(std::cin >> height >> width >> capacity >> obstacle_count >> operation_count)){
        test_edge_cases();
        test_large_grid();
        test_random();
        return 0;
    }
    std::vector<std::pair<int, int>> obstacles(obstacle_count);
    for(auto& [row, col]: obstacles) std::cin >> row >> col;
    OnlineSparseGridConnectedComponents grid(height, width, capacity, obstacles);
    for(int i = 0; i < operation_count; ++i){
        char operation;
        int row, col;
        std::cin >> operation >> row >> col;
        if(operation == '+') std::cout << grid.add_obstacle(row, col) << '\n';
        else if(operation == '-') std::cout << grid.erase_obstacle(row, col) << '\n';
        else std::cout << grid.component_size_at(row, col) << '\n';
    }
}
