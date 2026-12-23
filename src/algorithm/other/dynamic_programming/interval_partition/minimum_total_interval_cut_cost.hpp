#ifndef CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_INTERVAL_PARTITION_MINIMUM_TOTAL_INTERVAL_CUT_COST_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_INTERVAL_PARTITION_MINIMUM_TOTAL_INTERVAL_CUT_COST_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <functional>
#include <limits>
#include <queue>
#include <stdexcept>
#include <utility>
#include <vector>

inline long long minimum_total_interval_cut_cost(
    long long interval_length,
    const std::vector<long long>& cut_positions
){
    if(interval_length <= 0)[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: nonpositive interval_length "
            "(minimum_total_interval_cut_cost)."
        );
    }
    if(!std::is_sorted(cut_positions.begin(), cut_positions.end()))[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: positions are not sorted "
            "(minimum_total_interval_cut_cost)."
        );
    }
    if(cut_positions.empty()) return 0;

    // Hu-Tucker phase 1. The surviving leaves delimit gaps of compatible
    // internal nodes. Gap i starts at leaf i and ends at leaf gaps[i].next.
    // Leaves 0 and n + 1 are sentinels. Zero denotes an absent weight.
    struct Gap {
        long long weight = 0;
        std::size_t prev = 0, next = 0, root = 0;
    };
    const std::size_t n = cut_positions.size() + 1;
    std::vector<Gap> gaps(n + 2);
    for(std::size_t i = 1; i <= n + 1; ++i){
        gaps[i].prev = i - 1;
        gaps[i - 1].next = i;
    }
    long long previous = 0;
    for(std::size_t i = 1; i < n; ++i){
        const long long position = cut_positions[i - 1];
        if(position <= previous || position >= interval_length)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: invalid cut position "
                "(minimum_total_interval_cut_cost)."
            );
        }
        gaps[i].weight = position - previous;
        previous = position;
    }
    gaps[n].weight = interval_length - previous;

    // All leftist heaps share a pool. Node 0 is the empty heap.
    struct Node {
        long long weight = 0;
        std::size_t left = 0, right = 0, rank = 0;
    };
    std::vector<Node> nodes(n);
    auto meld = [&](auto&& self, std::size_t a, std::size_t b) -> std::size_t {
        if(a == 0) return b;
        if(b == 0) return a;
        if(nodes[b].weight < nodes[a].weight) std::swap(a, b);
        auto& root = nodes[a];
        root.right = self(self, root.right, b);
        if(nodes[root.left].rank < nodes[root.right].rank){
            std::swap(root.left, root.right);
        }
        root.rank = nodes[root.right].rank + 1;
        return a;
    };

    struct Choice {
        long long cost = 0;
        bool left = false, right = false;
    };
    auto cheapest = [&](std::size_t i){
        const long long left = gaps[i].weight, right = gaps[gaps[i].next].weight;
        const Node& root = nodes[gaps[i].root];
        // A nonempty right subtree implies a nonempty left subtree.
        const long long second = root.right == 0 ? nodes[root.left].weight
            : std::min(nodes[root.left].weight, nodes[root.right].weight);
        Choice best;
        auto consider = [&](long long a, long long b, bool use_left, bool use_right){
            if(a == 0 || b == 0) return;
            // Active nodes represent disjoint sets of leaves, so a + b <= L.
            if(best.cost == 0 || a + b < best.cost){
                best = {a + b, use_left, use_right};
            }
        };
        consider(left, root.weight, true, false);
        consider(left, right, true, true);
        consider(root.weight, second, false, false);
        consider(root.weight, right, false, true);
        return best;
    };

    using Entry = std::pair<long long, std::size_t>;
    std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> queue;
    for(std::size_t i = 1; i < n; ++i) queue.emplace(cheapest(i).cost, i);
    auto erase_leaf = [&](std::size_t i){
        const auto left = gaps[i].prev, right = gaps[i].next;
        gaps[left].root = meld(meld, gaps[left].root, gaps[i].root);
        gaps[left].next = right;
        gaps[right].prev = left;
        gaps[i].next = 0;
    };

    long long total = 0;
    for(std::size_t step = 1; step < n; ){
        auto [cost, i] = queue.top();
        queue.pop();
        // Discard obsolete entries and recompute the pair in case of a tie.
        if(gaps[i].next == 0) continue;
        const auto choice = cheapest(i);
        if(choice.cost != cost) continue;
        if(cost > std::numeric_limits<long long>::max() - total)[[unlikely]]{
            throw std::overflow_error("minimum_total_interval_cut_cost overflow");
        }
        total += cost;
        for(int k = 2 - choice.left - choice.right; k > 0; --k){
            const auto& root = nodes[gaps[i].root];
            gaps[i].root = meld(meld, root.left, root.right);
        }
        if(choice.right) erase_leaf(gaps[i].next);
        if(choice.left){
            erase_leaf(i);
            i = gaps[i].prev;
        }
        nodes[step] = {cost, 0, 0, 1};
        gaps[i].root = meld(meld, gaps[i].root, step);
        const auto next_cost = cheapest(i).cost;
        if(next_cost != 0) queue.emplace(next_cost, i);
        ++step;
    }
    return total;
}

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_INTERVAL_PARTITION_MINIMUM_TOTAL_INTERVAL_CUT_COST_HPP_INCLUDED
