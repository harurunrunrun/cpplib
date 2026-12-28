// competitive-verifier: STANDALONE

#include <cassert>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

#include "../../src/structure/fenwick_tree/fenwick_tree_2d.hpp"

void test_basic(){
    FenwickTree2D<long long, 4, 5> fw(std::vector<std::vector<long long>>{
        {1, 2, 3, 4},
        {5, 6, 7, 8},
        {9, 10, 11, 12},
    });

    assert(fw.height() == 3);
    assert(fw.width() == 4);
    assert(!fw.empty());
    assert(fw.prefix_sum(0, 0) == 0);
    assert(fw.prefix_sum(3, 4) == 78);
    assert(fw.sum(0, 0, 3, 4) == 78);
    assert(fw.sum(1, 1, 3, 3) == 34);
    assert(fw.get(2, 3) == 12);

    fw.add(1, 2, 10);
    assert(fw.get(1, 2) == 17);
    assert(fw.sum(1, 1, 3, 3) == 44);

    fw.set(0, 0, -5);
    assert(fw.get(0, 0) == -5);
    assert(fw.sum(0, 0, 1, 1) == -5);
    assert(fw.sum(0, 0, 3, 4) == 82);
}

void test_empty(){
    FenwickTree2D<int, 3, 4> fw(0, 4);
    assert(fw.height() == 0);
    assert(fw.width() == 4);
    assert(fw.empty());
    assert(fw.prefix_sum(0, 0) == 0);
}

void test_unsigned_point_access(){
    using Value = unsigned long long;
    constexpr Value max = std::numeric_limits<Value>::max();
    std::vector<std::vector<Value>> values(8, std::vector<Value>(8));
    for(int y = 0; y < 8; ++y){
        for(int x = 0; x < 8; ++x) values[y][x] = max - (y * 8 + x);
    }
    FenwickTree2D<Value, 8, 8> tree(values);
    for(int y = 0; y < 8; ++y){
        for(int x = 0; x < 8; ++x) assert(tree.get(y, x) == values[y][x]);
    }
    tree.set(7, 7, max);
    assert(tree.get(7, 7) == max);
    assert(tree.get(7, 6) == values[7][6]);
}

void test_row_build(){
    const std::vector<std::vector<int>> values{{2, 4, 6}, {-1, -3, -5}};
    FenwickTree2D<int, -1, 8> grid(values);
    assert(grid.sum(0, 0, 2, 3) == 3);
    assert(grid.get(1, 2) == -5);
    FenwickTree2D<int> empty_rows(std::vector<std::vector<int>>(3));
    assert(empty_rows.height() == 3 && empty_rows.sum(0, 0, 3, 0) == 0);

    // 浮動小数点では最後の 1 を加える前に大きな値同士を相殺する。
    FenwickTree2D<double> real(std::vector<std::vector<double>>{{-1e20, 0, 1, 1e20}});
    assert(real.prefix_sum(1, 4) == 1);
}

void test_exceptions(){
    bool thrown = false;
    try{
        FenwickTree2D<int, 2, 2> fw(3, 2);
    }catch(const std::runtime_error&){
        thrown = true;
    }
    assert(thrown);

    thrown = false;
    try{
        FenwickTree2D<int, 2, 2> fw(2, -1);
    }catch(const std::runtime_error&){
        thrown = true;
    }
    assert(thrown);

    thrown = false;
    try{
        FenwickTree2D<int, 3, 3> fw(std::vector<std::vector<int>>{{1, 2}, {3}});
    }catch(const std::runtime_error&){
        thrown = true;
    }
    assert(thrown);

    FenwickTree2D<int, 2, 2> fw(2, 2);
    thrown = false;
    try{
        fw.add(2, 0, 1);
    }catch(const std::runtime_error&){
        thrown = true;
    }
    assert(thrown);

    thrown = false;
    try{
        (void)fw.sum(1, 0, 0, 1);
    }catch(const std::runtime_error&){
        thrown = true;
    }
    assert(thrown);

    thrown = false;
    try{ (void)fw.prefix_sum(0, 3); }
    catch(const std::runtime_error&){ thrown = true; }
    assert(thrown);

    thrown = false;
    try{ (void)fw.get(-1, 0); }
    catch(const std::runtime_error&){ thrown = true; }
    assert(thrown);

    thrown = false;
    try{ fw.set(0, 2, 1); }
    catch(const std::runtime_error&){ thrown = true; }
    assert(thrown);
}

int main(){
    {FenwickTree2D<long long> f(13,17); f.add(12,16,7); f.add(0,0,-2); assert(f.sum(0,0,13,17)==5); assert(f.get(12,16)==7);}

    int h, w, q;
    if(std::cin >> h >> w >> q){
        std::vector<std::vector<long long>> a(
            static_cast<std::size_t>(h),
            std::vector<long long>(static_cast<std::size_t>(w))
        );
        for(auto& row: a){
            for(auto& x: row) std::cin >> x;
        }
        FenwickTree2D<long long, 32, 32> fw(a);
        while(q--){
            std::string type;
            std::cin >> type;
            if(type == "ADD"){
                int y, x;
                long long value;
                std::cin >> y >> x >> value;
                fw.add(y, x, value);
            }else if(type == "SET"){
                int y, x;
                long long value;
                std::cin >> y >> x >> value;
                fw.set(y, x, value);
            }else if(type == "GET"){
                int y, x;
                std::cin >> y >> x;
                std::cout << fw.get(y, x) << '\n';
            }else if(type == "SUM"){
                int y1, x1, y2, x2;
                std::cin >> y1 >> x1 >> y2 >> x2;
                std::cout << fw.sum(y1, x1, y2, x2) << '\n';
            }else if(type == "PREFIX"){
                int y, x;
                std::cin >> y >> x;
                std::cout << fw.prefix_sum(y, x) << '\n';
            }
        }
        return 0;
    }

    test_row_build();
    test_basic();
    test_empty();
    test_unsigned_point_access();
    test_exceptions();
}
