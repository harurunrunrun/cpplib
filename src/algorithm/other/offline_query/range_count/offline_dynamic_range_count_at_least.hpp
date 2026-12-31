#ifndef CPPLIB_SRC_ALGORITHM_OTHER_OFFLINE_QUERY_RANGE_COUNT_OFFLINE_DYNAMIC_RANGE_COUNT_AT_LEAST_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_OFFLINE_QUERY_RANGE_COUNT_OFFLINE_DYNAMIC_RANGE_COUNT_AT_LEAST_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

class OfflineDynamicRangeCountAtLeast{
    struct Operation{
        bool update;
        int first;
        int second;
        int value;
    };

    std::vector<int> initial_;
    std::vector<Operation> operations_;

    static int count_direct(const std::vector<int>& values, const Operation& op){
        int count = 0;
        for(int i = op.first; i < op.second; ++i) count += values[i] >= op.value;
        return count;
    }

public:
    explicit OfflineDynamicRangeCountAtLeast(std::vector<int> initial)
        : initial_(std::move(initial)){}

    int size() const{ return static_cast<int>(initial_.size()); }

    void add_set(int position, int value){
        if(position < 0 || size() <= position)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: index out of range "
                "(OfflineDynamicRangeCountAtLeast)."
            );
        }
        operations_.push_back({true, position, 0, value});
    }

    void add_count_at_least(int left, int right, int threshold){
        if(left < 0 || right < left || size() < right)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: range out of bounds "
                "(OfflineDynamicRangeCountAtLeast)."
            );
        }
        operations_.push_back({false, left, right, threshold});
    }

    std::vector<int> solve() const{
        const auto queries = static_cast<std::size_t>(std::count_if(
            operations_.begin(), operations_.end(), [](const Operation& op){ return !op.update; }
        ));
        const std::size_t updates = operations_.size() - queries;
        // Preserve the original distinct (position, value) limit.
        if(updates > static_cast<std::size_t>(std::numeric_limits<int>::max()) - initial_.size()){
            std::vector<std::pair<int, int>> points;
            for(int i = 0; i < size(); ++i) points.emplace_back(i, initial_[i]);
            for(const auto& op: operations_) if(op.update) points.emplace_back(op.first, op.value);
            std::sort(points.begin(), points.end());
            if(std::unique(points.begin(), points.end()) - points.begin() > std::numeric_limits<int>::max()){
                throw std::length_error("too many reserved rectangle points");
            }
        }
        if(queries == 0) return {};
        std::vector<int> current = initial_;
        std::vector<int> answer(queries);
        // Work on the distinct thresholds. Short queries cost less to scan
        // directly than to route through the divide and conquer.
        constexpr int scan_limit = 256;
        std::vector<int> thresholds;
        for(const auto& op: operations_){
            if(!op.update && op.second - op.first > scan_limit) thresholds.push_back(op.value);
        }
        // If every long query spans the array, only the value axis matters.
        const bool full_range = !thresholds.empty() && std::all_of(
            operations_.begin(), operations_.end(), [&](const Operation& op){
                return op.update || op.second - op.first <= scan_limit ||
                    (op.first == 0 && op.second == size());
            }
        );
        if(full_range && updates == 0){
            std::sort(current.begin(), current.end());
            std::size_t id = 0;
            for(const auto& op: operations_){
                if(op.second - op.first <= scan_limit){
                    answer[id++] = count_direct(initial_, op);
                }else{
                    const auto it = std::lower_bound(current.begin(), current.end(), op.value);
                    answer[id++] = static_cast<int>(current.end() - it);
                }
            }
            return answer;
        }
        std::sort(thresholds.begin(), thresholds.end());
        thresholds.erase(std::unique(thresholds.begin(), thresholds.end()), thresholds.end());

        const auto bit_size = full_range ? thresholds.size() : initial_.size();
        std::vector<int> bit(thresholds.empty() ? 0 : bit_size + 1);
        const auto prefix = [&](std::size_t i){
            int sum = 0;
            for(; i; i -= i & -i) sum += bit[i];
            return sum;
        };
        const auto add = [&](std::size_t i, int delta){
            for(++i; i < bit.size(); i += i & -i) bit[i] += delta;
        };
        // rank(x) counts thresholds <= x. For a threshold t, a value x is
        // below t exactly when rank(x) < rank(t). The last rank needs no slot.
        const auto rank = [&](int value){
            return static_cast<std::size_t>(
                std::upper_bound(thresholds.begin(), thresholds.end(), value) - thresholds.begin()
            );
        };
        // delta is +1 for insertion, -1 for removal and 0 for a query.
        struct Event{
            int value, left, right, delta;
            std::size_t id;
        };
        std::vector<Event> events;
        if(full_range){
            for(int value: initial_) add(rank(value), 1);
        }else if(!thresholds.empty()){
            events.reserve(initial_.size() + operations_.size());
            for(int i = 0; i < size(); ++i) events.push_back({initial_[i], i, 0, 1, 0});
        }
        std::size_t id = 0;
        for(const auto& op: operations_){
            if(op.update){
                int& old = current[op.first];
                if(old == op.value) continue;
                if(full_range){
                    add(rank(old), -1);
                    add(rank(op.value), 1);
                }else if(!thresholds.empty()){
                    events.push_back({old, op.first, 0, -1, 0});
                    events.push_back({op.value, op.first, 0, 1, 0});
                }
                old = op.value;
            }else{
                if(op.second - op.first <= scan_limit){
                    answer[id] = count_direct(current, op);
                }else if(full_range){
                    answer[id] = size() - prefix(rank(op.value));
                }else{
                    events.push_back({op.value, op.first, op.second, 0, id});
                }
                ++id;
            }
        }
        if(thresholds.empty() || full_range) return answer;
        std::vector<Event> buffer(events.size());
        // Split by threshold, keeping chronological order in each child.
        // High values qualify for every low query. Low values contribute
        // nothing to high queries. At a leaf, test the sole threshold directly.
        const auto solve_range = [&](auto&& self, std::size_t first, std::size_t last,
                                     std::size_t low, std::size_t high) -> void{
            const bool leaf = high - low == 1;
            const std::size_t mid = low + (high - low) / 2;
            const int pivot = thresholds[mid];
            std::size_t left = first, right = 0;
            for(std::size_t j = first; j < last; ++j){
                const Event e = events[j];
                if(e.delta != 0 && e.value >= pivot){
                    add(e.left, e.delta);
                }else if(e.delta == 0 && (leaf || e.value < pivot)){
                    answer[e.id] += prefix(e.right) - prefix(e.left);
                }
                if(leaf) continue;
                if(e.value < pivot) events[left++] = e;
                else buffer[right++] = e;
            }
            if(!leaf) std::copy_n(buffer.begin(), right, events.begin() + left);
            // Clear only the paths touched in this sweep before reusing the tree.
            for(std::size_t j = leaf ? first : left; j < last; ++j){
                const auto& e = events[j];
                if(e.delta == 0 || e.value < pivot) continue;
                for(std::size_t i = e.left + 1; i < bit.size(); i += i & -i) bit[i] = 0;
            }
            if(leaf) return;
            self(self, first, left, low, mid);
            self(self, left, last, mid, high);
        };
        solve_range(solve_range, 0, events.size(), 0, thresholds.size());
        return answer;
    }
};

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_OFFLINE_QUERY_RANGE_COUNT_OFFLINE_DYNAMIC_RANGE_COUNT_AT_LEAST_HPP_INCLUDED
