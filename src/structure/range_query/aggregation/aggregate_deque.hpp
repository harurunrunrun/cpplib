#ifndef CPPLIB_SRC_STRUCTURE_RANGE_QUERY_AGGREGATION_AGGREGATE_DEQUE_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_RANGE_QUERY_AGGREGATION_AGGREGATE_DEQUE_HPP_INCLUDED

#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

template<auto Monoid>
class AggregateDeque{
public:
    using value_type = typename decltype(Monoid)::S;

private:
    struct Node{
        value_type aggregate;
        value_type value;
    };

    std::vector<Node> front_stack_;
    std::vector<Node> back_stack_;

    template<bool Front, class U>
    static void append(std::vector<Node>& stack, U&& value){
        value_type aggregate = stack.empty() ? value
            : Front ? Monoid.op(value, stack.back().aggregate)
                    : Monoid.op(stack.back().aggregate, value);
        stack.emplace_back(
            std::move_if_noexcept(aggregate), std::forward<U>(value)
        );
    }

    template<bool ToFront>
    static void rebalance_and_pop(
        std::vector<Node>& source, std::vector<Node>& target
    ){
        // The opposite stack holds every element. Discard its bottom and
        // reverse the rest of the first half onto the empty stack.
        const std::size_t n = source.size();
        const std::size_t split = n - n / 2;
        std::vector<value_type> remaining;
        remaining.reserve(n - split);
        target.reserve(split - 1);
        for(std::size_t i = split; i > 1; --i){
            append<ToFront>(target, std::move_if_noexcept(source[i - 1].value));
        }
        // Only the half staying on the original side needs temporary storage.
        for(std::size_t i = split; i < n; ++i){
            remaining.push_back(std::move_if_noexcept(source[i].value));
        }
        source.clear();
        for(auto&& value: remaining){
            append<!ToFront>(source, std::move_if_noexcept(value));
        }
    }

public:
    AggregateDeque() = default;

    explicit AggregateDeque(std::size_t capacity){
        front_stack_.reserve(capacity);
        back_stack_.reserve(capacity);
    }

    [[nodiscard]] std::size_t size() const{
        return front_stack_.size() + back_stack_.size();
    }

    [[nodiscard]] bool empty() const{ return size() == 0; }

    void clear(){
        front_stack_.clear();
        back_stack_.clear();
    }

    void push_front(const value_type& value){
        append<true>(front_stack_, value);
    }

    void push_back(const value_type& value){
        append<false>(back_stack_, value);
    }

    const value_type& front(){
        if(!front_stack_.empty()) return front_stack_.back().value;
        if(back_stack_.empty())[[unlikely]]{
            throw std::runtime_error("AggregateDeque::front on an empty deque");
        }
        return back_stack_.front().value;
    }

    const value_type& back(){
        if(!back_stack_.empty()) return back_stack_.back().value;
        if(front_stack_.empty())[[unlikely]]{
            throw std::runtime_error("AggregateDeque::back on an empty deque");
        }
        return front_stack_.front().value;
    }

    void pop_front(){
        if(!front_stack_.empty()){
            front_stack_.pop_back();
            return;
        }
        if(back_stack_.empty())[[unlikely]]{
            throw std::runtime_error(
                "AggregateDeque::pop_front on an empty deque"
            );
        }
        rebalance_and_pop<true>(back_stack_, front_stack_);
    }

    void pop_back(){
        if(!back_stack_.empty()){
            back_stack_.pop_back();
            return;
        }
        if(front_stack_.empty())[[unlikely]]{
            throw std::runtime_error(
                "AggregateDeque::pop_back on an empty deque"
            );
        }
        rebalance_and_pop<false>(front_stack_, back_stack_);
    }

    [[nodiscard]] value_type fold() const{
        if(front_stack_.empty()){
            return back_stack_.empty()
                ? Monoid.e() : back_stack_.back().aggregate;
        }
        if(back_stack_.empty()) return front_stack_.back().aggregate;
        return Monoid.op(
            front_stack_.back().aggregate,
            back_stack_.back().aggregate
        );
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_RANGE_QUERY_AGGREGATION_AGGREGATE_DEQUE_HPP_INCLUDED
