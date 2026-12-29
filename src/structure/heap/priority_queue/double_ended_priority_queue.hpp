#ifndef CPPLIB_SRC_STRUCTURE_HEAP_PRIORITY_QUEUE_DOUBLE_ENDED_PRIORITY_QUEUE_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_HEAP_PRIORITY_QUEUE_DOUBLE_ENDED_PRIORITY_QUEUE_HPP_INCLUDED

#include <algorithm>
#include <array>
#include "../../array/static_or_vector.hpp"
#include <bit>
#include <functional>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

template<class T, int MAX_SIZE = -1, class Compare = std::less<T>>
struct DoubleEndedPriorityQueue{
    static_assert(MAX_SIZE == -1 || MAX_SIZE > 0);

private:
    template<class Left, class Right>
    static void swap_values(Left&& left, Right&& right){
        using std::swap;
        swap(std::forward<Left>(left), std::forward<Right>(right));
    }

    int count = 0;
    Compare comp;
    cpplib_detail::StaticOrVector<T, MAX_SIZE> heap;

    bool min_level(int index) const{
        int depth = static_cast<int>(std::bit_width(static_cast<unsigned>(index + 1))) - 1;
        return (depth & 1) == 0;
    }

    bool less_value(int lhs, int rhs) const{
        return comp(heap[static_cast<std::size_t>(lhs)], heap[static_cast<std::size_t>(rhs)]);
    }

    void bubble_up_min(int index){
        while(index >= 3){
            int grandparent = (index - 3) >> 2;
            if(!less_value(index, grandparent)) break;
            swap_values(heap[static_cast<std::size_t>(index)], heap[static_cast<std::size_t>(grandparent)]);
            index = grandparent;
        }
    }

    void bubble_up_max(int index){
        while(index >= 3){
            int grandparent = (index - 3) >> 2;
            if(!less_value(grandparent, index)) break;
            swap_values(heap[static_cast<std::size_t>(index)], heap[static_cast<std::size_t>(grandparent)]);
            index = grandparent;
        }
    }

    void bubble_up(int index){
        if(index == 0) return;
        int parent = (index - 1) >> 1;
        if(min_level(index)){
            if(less_value(parent, index)){
                swap_values(heap[static_cast<std::size_t>(parent)], heap[static_cast<std::size_t>(index)]);
                bubble_up_max(parent);
            }else{
                bubble_up_min(index);
            }
        }else{
            if(less_value(index, parent)){
                swap_values(heap[static_cast<std::size_t>(parent)], heap[static_cast<std::size_t>(index)]);
                bubble_up_min(parent);
            }else{
                bubble_up_max(index);
            }
        }
    }

    template<bool Min>
    bool precedes(int lhs, int rhs) const{
        if constexpr(Min) return less_value(lhs, rhs);
        else return less_value(rhs, lhs);
    }

    template<bool Min>
    int better(int first, int second) const{
        return precedes<Min>(second, first) ? second : first;
    }

    template<bool Min>
    int best_child(int index) const{
        const int child = index * 2 + 1;
        return child + 1 < count ? better<Min>(child, child + 1) : child;
    }

    template<bool Min>
    int best_descendant(int index) const{
        if(index >= count / 4) return best_child<Min>(index);
        const int grandchild = index * 4 + 3;
        if(count - grandchild >= 4){
            if constexpr(std::is_integral_v<T> &&
                         (std::is_same_v<Compare, std::less<T>> || std::is_same_v<Compare, std::greater<T>>)){
                // The opposite-level children cannot improve on their own children.
                // Keep the winning values as well as their indices to avoid indirect loads.
                const auto first = static_cast<std::size_t>(grandchild);
                const T a = heap[first], b = heap[first + 1];
                const T c = heap[first + 2], d = heap[first + 3];
                const bool use_b = Min ? comp(b, a) : comp(a, b);
                const bool use_d = Min ? comp(d, c) : comp(c, d);
                const T left = use_b ? b : a, right = use_d ? d : c;
                const bool use_right = Min ? comp(right, left) : comp(left, right);
                return grandchild + (use_right ? 2 + use_d : use_b);
            }
            const int left = better<Min>(grandchild, grandchild + 1);
            const int right = better<Min>(grandchild + 2, grandchild + 3);
            const int best_grandchild = better<Min>(left, right);
            return better<Min>(best_child<Min>(index), best_grandchild);
        }
        int best = best_child<Min>(index);
        for(int candidate = grandchild; candidate < count; candidate++){
            best = better<Min>(best, candidate);
        }
        return best;
    }

    template<bool Min>
    void trickle_down_level(int index){
        while(index < count / 2){
            const int next = best_descendant<Min>(index);
            if(!precedes<Min>(next, index)) return;
            swap_values(heap[static_cast<std::size_t>(next)], heap[static_cast<std::size_t>(index)]);
            const int parent = (next - 1) >> 1;
            if(parent == index) return;
            if(precedes<Min>(parent, next)){
                swap_values(heap[static_cast<std::size_t>(parent)], heap[static_cast<std::size_t>(next)]);
            }
            index = next;
        }
    }

    void trickle_down(int index){
        if(min_level(index)) trickle_down_level<true>(index);
        else trickle_down_level<false>(index);
    }

    int max_index() const{
        if(count == 1) return 0;
        if(count == 2) return 1;
        return less_value(1, 2) ? 2 : 1;
    }

    [[noreturn]] static void throw_empty(const char* operation){
        throw std::runtime_error(operation);
    }

public:
    explicit DoubleEndedPriorityQueue(const Compare& compare = Compare()): comp(compare){}

    explicit DoubleEndedPriorityQueue(
        const std::vector<T>& values,
        const Compare& compare = Compare()
    ): count(cpplib_detail::checked_int_size(values.size())), comp(compare){
        if(MAX_SIZE >= 0 && count > MAX_SIZE)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: capacity exceeded (DoubleEndedPriorityQueue)."
            );
        }
        heap.resize(values.size());
        for(int i = 0; i < count; i++) heap[static_cast<std::size_t>(i)] = values[static_cast<std::size_t>(i)];
        for(int i = count / 2 - 1; i >= 0; i--) trickle_down(i);
    }

    int size() const{ return count; }
    bool empty() const{ return count == 0; }
    void clear(){ count = 0; }

    typename cpplib_detail::StaticOrVector<T, MAX_SIZE>::const_reference min() const{
        if(count == 0)[[unlikely]]{
            throw_empty("library assertion fault: empty queue (DoubleEndedPriorityQueue::min).");
        }
        return heap[0];
    }

    typename cpplib_detail::StaticOrVector<T, MAX_SIZE>::const_reference max() const{
        if(count == 0)[[unlikely]]{
            throw_empty("library assertion fault: empty queue (DoubleEndedPriorityQueue::max).");
        }
        return heap[static_cast<std::size_t>(max_index())];
    }

    void push(const T& value){
        if(count == MAX_SIZE)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: capacity exceeded (DoubleEndedPriorityQueue::push)."
            );
        }
        if constexpr(MAX_SIZE < 0){
            if(count == std::numeric_limits<int>::max()) throw std::length_error("DoubleEndedPriorityQueue size overflow");
            T copy = value;
            heap.ensure(static_cast<std::size_t>(count) + 1);
            heap[static_cast<std::size_t>(count)] = std::move(copy);
        }else{
            heap[static_cast<std::size_t>(count)] = value;
        }
        bubble_up(count++);
    }

    T pop_min(){
        if(count == 0)[[unlikely]]{
            throw_empty("library assertion fault: empty queue (DoubleEndedPriorityQueue::pop_min).");
        }
        T result = std::move(heap[0]);
        count--;
        if(count > 0){
            heap[0] = std::move(heap[static_cast<std::size_t>(count)]);
            trickle_down_level<true>(0);
        }
        return result;
    }

    T pop_max(){
        if(count == 0)[[unlikely]]{
            throw_empty("library assertion fault: empty queue (DoubleEndedPriorityQueue::pop_max).");
        }
        int index = max_index();
        T result = std::move(heap[static_cast<std::size_t>(index)]);
        count--;
        if(index < count){
            heap[static_cast<std::size_t>(index)] = std::move(heap[static_cast<std::size_t>(count)]);
            trickle_down_level<false>(index);
        }
        return result;
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_HEAP_PRIORITY_QUEUE_DOUBLE_ENDED_PRIORITY_QUEUE_HPP_INCLUDED
