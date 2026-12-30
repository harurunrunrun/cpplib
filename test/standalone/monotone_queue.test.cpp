// competitive-verifier: STANDALONE

#include <cassert>
#include <functional>
#include <iostream>
#include <cassert>
#include <string>
#include <stdexcept>
#include <vector>

#include "../../src/algorithm/range/sliding_window/sliding_window_maximum.hpp"
#include "../../src/structure/range_query/extrema/monotone_queue.hpp"

template<class T>
void print_vector(const std::vector<T>& values){
    for(int i = 0; i < static_cast<int>(values.size()); i++){
        if(i) std::cout << ' ';
        std::cout << values[static_cast<std::size_t>(i)];
    }
    std::cout << '\n';
}

struct QueueValue{
    static inline int copies = 0;
    int key;

    explicit QueueValue(int key = 0): key(key){}
    QueueValue(const QueueValue& other): key(other.key){ ++copies; }
    QueueValue& operator=(const QueueValue& other){
        assert(this != &other);
        key = other.key;
        return *this;
    }
    QueueValue& operator=(QueueValue&&) noexcept = default;
    bool operator<(const QueueValue& other) const{ return key < other.key; }
};

void test_dynamic_push(){
    MonotoneMinQueue<QueueValue> queue;
    for(int i = 0; i < 4; ++i) queue.push(i, QueueValue(i));
    queue.expire(2);
    // 末尾が先頭に回り込んだ状態から拡張する。
    for(int i = 4; i < 7; ++i) queue.push(i, QueueValue(i));
    assert(queue.size() == 5 && queue.best().key == 2);
    queue.push(7, queue.best());
    assert(queue.size() == 1 && queue.best_index() == 7);
    assert(queue.best().key == 2 && QueueValue::copies == 0);
}

void self_test(){
    std::vector<int> values{4, 2, 2, 5, 1};
    assert((sliding_window_min<int, 8>(values, 3) == std::vector<int>{2, 2, 1}));
    assert((sliding_window_maximum(values, 3) == std::vector<int>{4, 5, 5}));

    MonotoneMinQueue<int, 8> queue;
    assert(queue.empty());
    assert(queue.size() == 0);
    queue.push(0, 3);
    queue.push(1, 3);
    assert(queue.size() == 1);
    assert(queue.best() == 3);
    assert(queue.best_index() == 1);
    queue.push(2, 4);
    queue.expire(2);
    assert(queue.best() == 4);
    assert(queue.best_index() == 2);
    queue.pop_front();
    assert(queue.empty());
    queue.clear();
    assert(queue.empty());

    MonotoneMaxQueue<int, 8> maximum;
    maximum.push(0, 1);
    maximum.push(1, 5);
    maximum.push(2, 3);
    assert(maximum.best() == 5);
    assert(maximum.best_index() == 1);
    assert((sliding_window_extreme<int, 8>(
        values, 3, std::greater<int>{}) == std::vector<int>{4, 5, 5}));

    for(int operation = 0; operation < 3; ++operation){
        bool thrown = false;
        try{
            if(operation == 0) queue.pop_front();
            if(operation == 1) (void)queue.best();
            if(operation == 2) (void)queue.best_index();
        }catch(const std::runtime_error&){
            thrown = true;
        }
        assert(thrown);
    }

    MonotoneMinQueue<int, 2> full;
    full.push(0, 1);
    full.push(1, 2);
    bool thrown = false;
    try{ full.push(2, 3); }
    catch(const std::runtime_error&){ thrown = true; }
    assert(thrown);
    thrown = false;
    try{ full.push(1, 0); }
    catch(const std::runtime_error&){ thrown = true; }
    assert(thrown);

    for(int window: {0, 4, 9}){
        thrown = false;
        try{ (void)sliding_window_min<int, 3>(values, window); }
        catch(const std::runtime_error&){ thrown = true; }
        assert(thrown);
    }
}

int main(){
    test_dynamic_push();
    {
        MonotoneMinQueue<bool> values;
        values.push(0, true); values.push(1, false);
        assert(!values.best()); values.push(2, values.best());
        assert(!values.best()); values.expire(2); assert(!values.best());
    }
    {
        // Equal keys retain the newest index, even across ring wraparound.
        const std::vector<int> a{10, 21, 32, 43, 51, 61, 71, 82, 92};
        const auto by_key = [](int x, int y){ return x % 10 < y % 10; };
        const std::vector<int> expected{10, 21, 51, 61, 71, 71, 71};
        assert(sliding_window_extreme(a, 3, by_key) == expected);
        assert((sliding_window_extreme<int, 3>(a, 3, by_key) == expected));
        assert(sliding_window_min(a, 1) == a);
        const auto mutable_less = [](int& x, const int& y){ return x < y; };
        assert(sliding_window_extreme(a, 3, mutable_less) == sliding_window_min(a, 3));
    }
    // Dynamic storage: verify growth and retained values.
    {
        MonotoneMinQueue<int> queue;
        for(int i = 0; i < 1000; ++i){
            queue.push(i, i); queue.expire(i - 64);
            assert(queue.best() == std::max(0, i - 64));
        }
        queue.push(1000, queue.best()); assert(queue.best() == 935);
        const auto result = sliding_window_min(std::vector<int>{3, 1, 4, 2}, 2);
        assert((result == std::vector<int>{1, 1, 2}));
    }
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int test_count;
    if(!(std::cin >> test_count)){
        self_test();
        return 0;
    }
    while(test_count--){
        int n, window;
        std::cin >> n >> window;
        std::vector<int> values(static_cast<std::size_t>(n));
        for(int& value: values) std::cin >> value;

        print_vector(sliding_window_min<int, 512>(values, window));
        print_vector(sliding_window_maximum(values, window));

        MonotoneMinQueue<int, 512> queue;
        std::vector<long long> best_indices;
        for(int i = 0; i < n; i++){
            queue.expire(static_cast<long long>(i) - window + 1);
            queue.push(i, values[static_cast<std::size_t>(i)]);
            if(i + 1 >= window) best_indices.push_back(queue.best_index());
        }
        print_vector(best_indices);
    }
}
