#ifndef CPPLIB_SRC_STRUCTURE_HEAP_MELDABLE_BINOMIAL_HEAP_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_HEAP_MELDABLE_BINOMIAL_HEAP_HPP_INCLUDED

#include <bit>
#include <cstddef>
#include <functional>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

template<class T, class Compare = std::less<T>>
class BinomialHeap {
    struct Node {
        T value;
        std::unique_ptr<Node> child;
        std::unique_ptr<Node> sibling;
        explicit Node(T value_) : value(std::move(value_)) {}
    };
    std::vector<std::unique_ptr<Node>> roots_;
    std::size_t size_ = 0;
    Compare compare_;

    std::unique_ptr<Node> link(
        std::unique_ptr<Node> a, std::unique_ptr<Node> b
    ) {
        if (compare_(b->value, a->value)) std::swap(a, b);
        b->sibling = std::move(a->child);
        a->child = std::move(b);
        return a;
    }

    void add_tree(std::unique_ptr<Node> tree, std::size_t order) {
        if (roots_.size() <= order) roots_.resize(order + 1);
        while (roots_[order]) {
            tree = link(std::move(tree), std::move(roots_[order]));
            ++order;
            if (roots_.size() <= order) roots_.resize(order + 1);
        }
        roots_[order] = std::move(tree);
    }

    template<class C>
    std::size_t best_order(C& compare) const {
        // A tree of order i exists exactly when bit i of size_ is set.
        std::size_t best = std::countr_zero(size_);
        for (auto bits = size_ & (size_ - 1); bits; bits &= bits - 1) {
            const std::size_t i = std::countr_zero(bits);
            if (compare(roots_[i]->value, roots_[best]->value)) best = i;
        }
        return best;
    }

public:
    BinomialHeap() = default;
    explicit BinomialHeap(Compare compare) : compare_(std::move(compare)) {}
    BinomialHeap(BinomialHeap&& other) noexcept
        requires std::is_move_constructible_v<Compare>
        : roots_(std::move(other.roots_)), size_(std::exchange(other.size_, 0)),
          compare_(std::move(other.compare_)) {}
    BinomialHeap& operator=(BinomialHeap&& other) noexcept
        requires std::is_move_assignable_v<Compare> {
        if (this != &other) {
            roots_ = std::move(other.roots_);
            size_ = std::exchange(other.size_, 0);
            compare_ = std::move(other.compare_);
        }
        return *this;
    }
    BinomialHeap(const BinomialHeap&) = delete;
    BinomialHeap& operator=(const BinomialHeap&) = delete;

    [[nodiscard]] bool empty() const noexcept { return size_ == 0; }
    [[nodiscard]] std::size_t size() const noexcept { return size_; }
    const T& top() const {
        if (empty()) {
            throw std::out_of_range("BinomialHeap::top on empty heap");
        }
        return roots_[best_order(compare_)]->value;
    }
    void push(const T& value) {
        add_tree(std::make_unique<Node>(value), 0);
        ++size_;
    }
    void push(T&& value) {
        add_tree(std::make_unique<Node>(std::move(value)), 0);
        ++size_;
    }
    void meld(BinomialHeap&& other) {
        if (this == &other) return;
        for (std::size_t order = 0; order < other.roots_.size(); ++order) {
            if (other.roots_[order]) {
                add_tree(std::move(other.roots_[order]), order);
            }
        }
        size_ += other.size_;
        other.size_ = 0;
        other.roots_.clear();
    }
    void pop() {
        if (empty()) throw std::out_of_range("BinomialHeap::pop on empty heap");
        const std::size_t best = best_order(compare_);
        auto children = std::move(roots_[best]->child);
        roots_[best].reset();
        std::size_t order = best;
        while (children) {
            auto next = std::move(children->sibling);
            children->sibling.reset();
            --order;
            add_tree(std::move(children), order);
            children = std::move(next);
        }
        --size_;
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_HEAP_MELDABLE_BINOMIAL_HEAP_HPP_INCLUDED
