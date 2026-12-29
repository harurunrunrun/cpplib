#ifndef CPPLIB_SRC_APPROXIMATE_PACKING_ADVANCED_BIN_PACKING_HPP_INCLUDED
#define CPPLIB_SRC_APPROXIMATE_PACKING_ADVANCED_BIN_PACKING_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <numeric>
#include <set>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

#include "bin_packing.hpp"

namespace approximate::packing {

template<class Size>
[[nodiscard]] BinPackingResult<Size> next_fit_decreasing_bin_packing(
    const std::vector<Size>& item_size,
    const Size& capacity
) {
    return next_fit_bin_packing(item_size, capacity, true);
}

template<class Size>
[[nodiscard]] BinPackingResult<Size> first_fit_decreasing_bin_packing(
    const std::vector<Size>& item_size,
    const Size& capacity
) {
    return first_fit_bin_packing(item_size, capacity, true);
}

template<class Size>
[[nodiscard]] BinPackingResult<Size> best_fit_decreasing_bin_packing(
    const std::vector<Size>& item_size,
    const Size& capacity
) {
    return best_fit_bin_packing(item_size, capacity, true);
}

template<class Size>
[[nodiscard]] BinPackingResult<Size> worst_fit_decreasing_bin_packing(
    const std::vector<Size>& item_size,
    const Size& capacity
) {
    return worst_fit_bin_packing(item_size, capacity, true);
}

template<class Size>
[[nodiscard]] BinPackingResult<Size> almost_worst_fit_bin_packing(
    const std::vector<Size>& item_size,
    const Size& capacity,
    bool decreasing = false
) {
    internal::validate_items(item_size, capacity);
    BinPackingResult<Size> result;
    result.bin_of_item.resize(item_size.size());
    std::set<std::pair<Size, std::size_t>> available;
    for(const std::size_t item :
        internal::packing_order(item_size, decreasing)){
        const auto first_fitting =
            available.lower_bound({item_size[item], 0});
        std::size_t bin = result.remaining_capacity.size();
        if(first_fitting != available.end()){
            auto selected = std::prev(available.end());
            if(selected != first_fitting){
                --selected;
            }
            bin = selected->second;
            available.erase(selected);
        }else{
            result.remaining_capacity.push_back(capacity);
        }
        result.bin_of_item[item] = bin;
        result.remaining_capacity[bin] =
            result.remaining_capacity[bin] - item_size[item];
        available.emplace(result.remaining_capacity[bin], bin);
    }
    return result;
}

namespace advanced_bin_packing_internal {

template<class Size>
std::size_t harmonic_class(
    const Size& size,
    const Size& capacity,
    std::size_t class_count
) {
    const long double ratio = static_cast<long double>(size)
        / static_cast<long double>(capacity);
    for(std::size_t group = 1; group < class_count; ++group){
        if(ratio > 1.0L / static_cast<long double>(group + 1)){
            return group;
        }
    }
    return class_count;
}

template<class Size>
BinPackingResult<Size> harmonic_impl(
    const std::vector<Size>& item_size,
    const Size& capacity,
    std::size_t class_count,
    bool first_fit_small
) {
    internal::validate_items(item_size, capacity);
    if(class_count < 2){
        throw std::invalid_argument(
            "harmonic packing requires at least two classes"
        );
    }
    std::vector<std::vector<std::size_t>> classes(class_count + 1);
    for(std::size_t item = 0; item < item_size.size(); ++item){
        classes[harmonic_class(
            item_size[item], capacity, class_count
        )].push_back(item);
    }
    BinPackingResult<Size> result;
    result.bin_of_item.resize(item_size.size());
    for(std::size_t group = 1; group < class_count; ++group){
        std::size_t in_current = group;
        std::size_t bin = 0;
        for(const std::size_t item : classes[group]){
            if(in_current == group){
                bin = result.remaining_capacity.size();
                result.remaining_capacity.push_back(capacity);
                in_current = 0;
            }
            result.bin_of_item[item] = bin;
            result.remaining_capacity[bin] =
                result.remaining_capacity[bin] - item_size[item];
            ++in_current;
        }
    }
    const auto& small = classes[class_count];
    const std::size_t offset = result.bin_count();
    internal::FirstFitTree<Size> tree(first_fit_small ? small.size() : 0);
    std::size_t current = offset;
    for(const std::size_t item : small){
        std::size_t bin = result.bin_count();
        if(first_fit_small){
            const std::size_t local = tree.first_at_least(item_size[item]);
            if(local < bin - offset) bin = offset + local;
        }else if(current < result.bin_count()
                 && !(result.remaining_capacity[current] < item_size[item])){
            bin = current;
        }
        if(bin == result.bin_count()){
            result.remaining_capacity.push_back(capacity);
            current = bin;
        }
        result.bin_of_item[item] = bin;
        result.remaining_capacity[bin] =
            result.remaining_capacity[bin] - item_size[item];
        if(first_fit_small) tree.set(bin - offset, result.remaining_capacity[bin]);
    }
    return result;
}

template<class Size>
std::size_t first_fitting_bin(
    const BinPackingResult<Size>& result,
    const Size& size,
    const std::vector<unsigned char>* allowed = nullptr
) {
    for(std::size_t bin = 0; bin < result.remaining_capacity.size(); ++bin){
        if(allowed != nullptr && (*allowed)[bin] == 0) continue;
        if(!(result.remaining_capacity[bin] < size)) return bin;
    }
    return result.remaining_capacity.size();
}

template<class Size>
void place_item(
    BinPackingResult<Size>& result,
    const std::vector<Size>& item_size,
    std::size_t item,
    std::size_t bin,
    const Size& capacity
) {
    if(bin == result.remaining_capacity.size()){
        result.remaining_capacity.push_back(capacity);
    }
    result.bin_of_item[item] = bin;
    result.remaining_capacity[bin] =
        result.remaining_capacity[bin] - item_size[item];
}

template<class Size>
void finish_indexed_mffd(
    BinPackingResult<Size>& result,
    const std::vector<Size>& item_size,
    const Size& capacity,
    const std::vector<std::size_t>& order,
    std::size_t pos,
    std::size_t large_count
) {
    const auto needs_best_fit = [&](const Size& size){
        return static_cast<long double>(size) / static_cast<long double>(capacity)
            > 1.0L / 6.0L;
    };
    internal::FirstFitTree<Size> tree(order.size());
    for(std::size_t bin = 0; bin < result.bin_count(); ++bin){
        tree.set(bin, result.remaining_capacity[bin]);
    }
    // In decreasing order, large items occupy exactly the first large_count bins.
    std::set<std::pair<Size, std::size_t>> large;
    if(needs_best_fit(item_size[order[pos]])){
        for(std::size_t bin = 0; bin < large_count; ++bin){
            large.emplace_hint(large.end(), result.remaining_capacity[bin], bin);
        }
    }
    for(; pos < order.size(); ++pos){
        const std::size_t item = order[pos];
        const Size size = item_size[item];
        if(size == Size{}){
            place_item(result, item_size, item, 0, capacity);
            continue;
        }
        if(!large.empty() && needs_best_fit(size)){
            auto best = large.lower_bound({size, 0});
            if(best != large.end()){
                if constexpr(std::is_floating_point_v<Size>){
                    // Distinct capacities can tie after subtraction. Check the
                    // smallest bin index in each group with the same score.
                    const Size score = best->first - size;
                    auto group = best;
                    while(best->second != 0){
                        group = large.upper_bound({group->first, large_count});
                        if(group == large.end()) break;
                        const Size next_score = group->first - size;
                        if(score < next_score) break;
                        if(group->second < best->second) best = group;
                    }
                }
                auto node = large.extract(best);
                const std::size_t bin = node.value().second;
                place_item(result, item_size, item, bin, capacity);
                node.value().first = result.remaining_capacity[bin];
                large.insert(std::move(node));
                tree.set(bin, result.remaining_capacity[bin]);
                continue;
            }
        }
        // Once a tiny item changes a large bin, no later item uses best fit.
        const std::size_t bin = std::min(tree.first_at_least(size), result.bin_count());
        place_item(result, item_size, item, bin, capacity);
        tree.set(bin, result.remaining_capacity[bin]);
    }
}

}  // namespace advanced_bin_packing_internal

template<class Size>
[[nodiscard]] BinPackingResult<Size> harmonic_bin_packing(
    const std::vector<Size>& item_size,
    const Size& capacity,
    std::size_t class_count = 10
) {
    return advanced_bin_packing_internal::harmonic_impl(
        item_size, capacity, class_count, false
    );
}

template<class Size>
[[nodiscard]] BinPackingResult<Size> harmonic_fit_bin_packing(
    const std::vector<Size>& item_size,
    const Size& capacity,
    std::size_t class_count = 10
) {
    return harmonic_bin_packing(item_size, capacity, class_count);
}

template<class Size>
[[nodiscard]] BinPackingResult<Size> harmonic_first_fit_bin_packing(
    const std::vector<Size>& item_size,
    const Size& capacity,
    std::size_t class_count = 10
) {
    return advanced_bin_packing_internal::harmonic_impl(
        item_size, capacity, class_count, true
    );
}

template<class Size>
[[nodiscard]] BinPackingResult<Size> refined_first_fit_bin_packing(
    const std::vector<Size>& item_size,
    const Size& capacity
) {
    using namespace advanced_bin_packing_internal;
    internal::validate_items(item_size, capacity);
    BinPackingResult<Size> result;
    result.bin_of_item.resize(item_size.size());
    // Use global bin indices in both trees so small items can take the
    // first fitting bin across the two classes.
    internal::FirstFitTree<Size> regular(item_size.size());
    internal::FirstFitTree<Size> reserved(item_size.size());
    std::size_t medium_count = 0;
    for(std::size_t item = 0; item < item_size.size(); ++item){
        const Size& size = item_size[item];
        // Zero also matches unused leaves. An existing first bin always fits
        // and neither its class nor its remaining capacity changes.
        if(!(Size{} < size) && result.bin_count() != 0){
            place_item(result, item_size, item, 0, capacity);
            continue;
        }
        const long double ratio = static_cast<long double>(size)
            / static_cast<long double>(capacity);
        std::size_t bin = result.bin_count();
        bool use_reserved = false;
        if(ratio > 0.5L){
            bin = reserved.first_at_least(size);
            if(bin < result.bin_count()) reserved.set(bin, Size{});
        }else if(ratio > 0.4L){
            use_reserved = ++medium_count % 6U == 0U;
            if(!use_reserved) bin = regular.first_at_least(size);
        }else{
            bin = regular.first_at_least(size);
            const std::size_t candidate = reserved.first_at_least(size);
            if(candidate < bin){
                bin = candidate;
                use_reserved = true;
            }
        }
        bin = std::min(bin, result.bin_count());
        place_item(result, item_size, item, bin, capacity);
        (use_reserved ? reserved : regular).set(bin, result.remaining_capacity[bin]);
    }
    return result;
}

template<class Size>
[[nodiscard]] BinPackingResult<Size>
modified_first_fit_decreasing_bin_packing(
    const std::vector<Size>& item_size,
    const Size& capacity
) {
    using namespace advanced_bin_packing_internal;
    internal::validate_items(item_size, capacity);
    std::vector<std::size_t> order =
        internal::packing_order(item_size, true);
    BinPackingResult<Size> result;
    result.bin_of_item.resize(item_size.size());
    std::vector<std::size_t> large_bins;
    for(std::size_t pos = 0; pos < order.size(); ++pos){
        const std::size_t item = order[pos];
        const long double ratio = static_cast<long double>(item_size[item])
            / static_cast<long double>(capacity);
        std::size_t bin = result.remaining_capacity.size();
        if(ratio > 0.5L){
            place_item(result, item_size, item, bin, capacity);
            large_bins.push_back(bin);
            continue;
        }
        if constexpr(std::is_arithmetic_v<Size> && !std::is_same_v<Size, bool>){
            // Build the indices only when enough nonzero items and bins remain
            // to amortize their cost. Keep custom size types on the original path.
            constexpr std::size_t threshold = 256;
            if(bin >= threshold && order.size() - pos >= threshold
               && item_size[order[pos + threshold - 1]] > Size{}){
                finish_indexed_mffd(result, item_size, capacity, order, pos, large_bins.size());
                return result;
            }
        }
        if(ratio > 1.0L / 6.0L){
            Size best_remaining{};
            bool found = false;
            for(const std::size_t candidate : large_bins){
                if(result.remaining_capacity[candidate] < item_size[item]){
                    continue;
                }
                const Size remaining =
                    result.remaining_capacity[candidate] - item_size[item];
                if(!found || remaining < best_remaining){
                    found = true;
                    best_remaining = remaining;
                    bin = candidate;
                }
            }
        }
        if(bin == result.remaining_capacity.size()){
            bin = first_fitting_bin(result, item_size[item]);
        }
        place_item(result, item_size, item, bin, capacity);
    }
    return result;
}

template<class Size>
[[nodiscard]] BinPackingResult<Size> mffd_bin_packing(
    const std::vector<Size>& item_size,
    const Size& capacity
) {
    return modified_first_fit_decreasing_bin_packing(item_size, capacity);
}

}  // namespace approximate::packing

#endif  // CPPLIB_SRC_APPROXIMATE_PACKING_ADVANCED_BIN_PACKING_HPP_INCLUDED
