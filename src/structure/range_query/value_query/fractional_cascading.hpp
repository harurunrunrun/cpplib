#ifndef CPPLIB_SRC_STRUCTURE_RANGE_QUERY_VALUE_QUERY_FRACTIONAL_CASCADING_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_RANGE_QUERY_VALUE_QUERY_FRACTIONAL_CASCADING_HPP_INCLUDED

#include <algorithm>
#include <stdexcept>
#include <utility>
#include <vector>

template<class T>
class FractionalCascading{
    struct Entry{ T value; int current, next; };
    std::vector<std::vector<T>> catalogs_;
    std::vector<std::vector<Entry>> merged_;

public:
    FractionalCascading() = default;
    explicit FractionalCascading(std::vector<std::vector<T>> catalogs): catalogs_(std::move(catalogs)){
        for(auto& catalog: catalogs_) if(!std::is_sorted(catalog.begin(), catalog.end()))
            throw std::invalid_argument("FractionalCascading: catalog is not sorted");
        merged_.resize(catalogs_.size());
        for(int layer = static_cast<int>(catalogs_.size()) - 1; layer >= 0; --layer){
            const auto& catalog = catalogs_[layer];
            const std::vector<Entry>* next =
                layer + 1 < static_cast<int>(catalogs_.size())
                    ? &merged_[layer + 1] : nullptr;
            std::vector<T> values;
            values.reserve(
                catalog.size() + (next == nullptr ? 0 : next->size() / 2)
            );
            std::size_t current = 0;
            std::size_t sampled = 1;
            while(current < catalog.size() ||
                  (next != nullptr && sampled < next->size())){
                if(next == nullptr || sampled >= next->size() ||
                   (current < catalog.size() &&
                    !((*next)[sampled].value < catalog[current]))){
                    values.push_back(catalog[current++]);
                }else{
                    values.push_back((*next)[sampled].value);
                    sampled += 2;
                }
            }
            values.erase(std::unique(values.begin(), values.end()), values.end());
            auto& output = merged_[layer];
            output.reserve(values.size());
            std::size_t current_position = 0;
            std::size_t next_position = 0;
            for(const T& value: values){
                while(current_position < catalog.size() &&
                      catalog[current_position] < value){
                    ++current_position;
                }
                while(next != nullptr && next_position < next->size() &&
                      (*next)[next_position].value < value){
                    ++next_position;
                }
                output.push_back({
                    value,
                    static_cast<int>(current_position),
                    layer + 1 == static_cast<int>(catalogs_.size())
                        ? 0 : static_cast<int>(next_position)
                });
            }
        }
    }
    int catalog_count() const noexcept { return static_cast<int>(catalogs_.size()); }
    std::vector<int> lower_bounds(const T& value) const {
        std::vector<int> answer(catalogs_.size());
        if(catalogs_.empty()) return answer;
        int position = static_cast<int>(std::lower_bound(merged_[0].begin(), merged_[0].end(), value,
            [](const Entry& entry, const T& target){ return entry.value < target; }) - merged_[0].begin());
        for(int layer = 0; layer < static_cast<int>(catalogs_.size()); ++layer){
            if(position == static_cast<int>(merged_[layer].size())){
                answer[layer] = static_cast<int>(catalogs_[layer].size());
                if(layer + 1 < static_cast<int>(catalogs_.size())) position = static_cast<int>(merged_[layer + 1].size());
            }else{
                answer[layer] = merged_[layer][position].current;
                position = merged_[layer][position].next;
            }
            if(layer + 1 < static_cast<int>(catalogs_.size())){
                while(position > 0 && !(merged_[layer + 1][position - 1].value < value)) --position;
            }
        }
        return answer;
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_RANGE_QUERY_VALUE_QUERY_FRACTIONAL_CASCADING_HPP_INCLUDED
