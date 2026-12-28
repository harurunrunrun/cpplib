#ifndef CPPLIB_SRC_STRUCTURE_RANGE_QUERY_AGGREGATION_AGGREGATE_QUEUE_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_RANGE_QUERY_AGGREGATION_AGGREGATE_QUEUE_HPP_INCLUDED

#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

template<auto Monoid>
class AggregateQueue{
public:
    using value_type = typename decltype(Monoid)::S;

private:
    struct Node{
        value_type aggregate;
        value_type value;
    };

    std::vector<Node> front_stack_;
    std::vector<Node> back_stack_;

    void transfer_and_pop(){
        // Index zero is the element being removed.
        if(back_stack_.size() > 1){
            front_stack_.reserve(back_stack_.size() - 1);
            const auto& last = back_stack_.back().value;
            front_stack_.emplace_back(last, last);
            back_stack_.pop_back();
        }
        while(back_stack_.size() > 1){
            auto& value = back_stack_.back().value;
            front_stack_.emplace_back(
                Monoid.op(value, front_stack_.back().aggregate), std::move(value)
            );
            back_stack_.pop_back();
        }
        back_stack_.pop_back();
    }

public:
    AggregateQueue() = default;

    explicit AggregateQueue(std::size_t capacity){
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

    void push(const value_type& value){
        value_type aggregate = back_stack_.empty()
            ? value
            : Monoid.op(back_stack_.back().aggregate, value);
        back_stack_.emplace_back(std::move_if_noexcept(aggregate), value);
    }

    void push(value_type&& value){
        value_type aggregate = back_stack_.empty()
            ? value
            : Monoid.op(back_stack_.back().aggregate, value);
        back_stack_.emplace_back(
            std::move_if_noexcept(aggregate), std::move(value)
        );
    }

    const value_type& front(){
        if(!front_stack_.empty()) return front_stack_.back().value;
        if(back_stack_.empty())[[unlikely]]{
            throw std::runtime_error("AggregateQueue::front on an empty queue");
        }
        return back_stack_.front().value;
    }

    void pop(){
        if(!front_stack_.empty()){
            front_stack_.pop_back();
            return;
        }
        if(back_stack_.empty())[[unlikely]]{
            throw std::runtime_error("AggregateQueue::pop on an empty queue");
        }
        transfer_and_pop();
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

#endif  // CPPLIB_SRC_STRUCTURE_RANGE_QUERY_AGGREGATION_AGGREGATE_QUEUE_HPP_INCLUDED
