#ifndef CPPLIB_SRC_APPROXIMATE_SET_COVER_DETAIL_SET_SYSTEM_HPP_INCLUDED
#define CPPLIB_SRC_APPROXIMATE_SET_COVER_DETAIL_SET_SYSTEM_HPP_INCLUDED

#include <cstddef>
#include <queue>
#include <stdexcept>
#include <utility>
#include <vector>

namespace approximate::set_cover::detail {

struct SetSystem {
    std::vector<std::vector<std::size_t>> sets;
    std::vector<std::vector<std::size_t>> incidence;
};

[[nodiscard]] inline SetSystem normalize_set_system(
    std::size_t universe_size,
    const std::vector<std::vector<std::size_t>>& input
){
    SetSystem result;
    result.sets.resize(input.size());
    result.incidence.resize(universe_size);
    for(std::size_t set_index = 0; set_index < input.size(); ++set_index){
        std::size_t unique_count = 0;
        for(const std::size_t element : input[set_index]){
            if(element >= universe_size){
                throw std::out_of_range("set element is outside the universe");
            }
            auto& indices = result.incidence[element];
            if(!indices.empty() && indices.back() == set_index) continue;
            indices.push_back(set_index);
            ++unique_count;
        }
        result.sets[set_index].reserve(unique_count);
    }
    // Transpose the deduplicated incidence lists in increasing element order.
    for(std::size_t element = 0; element < universe_size; ++element){
        for(const std::size_t set_index : result.incidence[element]){
            result.sets[set_index].push_back(element);
        }
    }
    return result;
}

struct GainEntry {
    std::size_t gain;
    std::size_t index;
};

struct GainEntryLess {
    [[nodiscard]] bool operator()(const GainEntry& left, const GainEntry& right) const noexcept {
        if(left.gain != right.gain) return left.gain < right.gain;
        return left.index > right.index;
    }
};

inline void cover_set(
    std::size_t selected,
    const SetSystem& system,
    std::vector<bool>& covered,
    std::vector<std::size_t>& gains,
    auto&& on_gain_changed
){
    for(const std::size_t element : system.sets[selected]){
        if(covered[element]) continue;
        covered[element] = true;
        for(const std::size_t set_index : system.incidence[element]){
            --gains[set_index];
            on_gain_changed(set_index, gains[set_index]);
        }
    }
}

template<class Less>
[[nodiscard]] std::vector<std::size_t> select_sets(
    const SetSystem& system,
    std::vector<bool>& covered,
    std::size_t maximum_sets,
    Less less
){
    std::vector<std::size_t> gains(system.sets.size());
    std::vector<GainEntry> entries;
    entries.reserve(system.sets.size());
    for(std::size_t index = 0; index < system.sets.size(); ++index){
        gains[index] = system.sets[index].size();
        if(gains[index] != 0) entries.push_back({gains[index], index});
    }
    std::priority_queue<GainEntry, std::vector<GainEntry>, Less> heap(less, std::move(entries));
    std::vector<std::size_t> selected;
    std::size_t remaining = covered.size();
    while(selected.size() < maximum_sets && remaining != 0 && !heap.empty()){
        const GainEntry entry = heap.top();
        heap.pop();
        // Gains only decrease. A stale entry bounds its current priority from
        // above, so it only needs to be refreshed when it reaches the top.
        const std::size_t gain = gains[entry.index];
        if(gain == 0) continue;
        if(gain != entry.gain){
            heap.push({gain, entry.index});
            continue;
        }
        selected.push_back(entry.index);
        remaining -= gain;
        cover_set(entry.index, system, covered, gains, [](std::size_t, std::size_t){});
    }
    return selected;
}

[[nodiscard]] inline std::vector<std::size_t> collect_elements(
    const std::vector<bool>& covered,
    bool desired_state
){
    std::vector<std::size_t> result;
    for(std::size_t element = 0; element < covered.size(); ++element){
        if(covered[element] == desired_state) result.push_back(element);
    }
    return result;
}

}  // namespace approximate::set_cover::detail

#endif  // CPPLIB_SRC_APPROXIMATE_SET_COVER_DETAIL_SET_SYSTEM_HPP_INCLUDED
