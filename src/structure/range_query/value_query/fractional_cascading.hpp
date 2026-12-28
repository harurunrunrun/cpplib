#ifndef CPPLIB_SRC_STRUCTURE_RANGE_QUERY_VALUE_QUERY_FRACTIONAL_CASCADING_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_RANGE_QUERY_VALUE_QUERY_FRACTIONAL_CASCADING_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <vector>

template<class T>
class FractionalCascading{
    struct Entry{ T value; int current, next; };
    std::vector<int> sizes_;
    std::vector<std::vector<Entry>> merged_;

public:
    FractionalCascading() = default;
    explicit FractionalCascading(std::vector<std::vector<T>> catalogs){
        sizes_.resize(catalogs.size());
        merged_.resize(catalogs.size());
        const std::vector<Entry> empty;
        for(std::size_t layer = catalogs.size(); layer-- > 0;){
            const auto& catalog = catalogs[layer];
            if(!std::is_sorted(catalog.begin(), catalog.end())){
                throw std::invalid_argument("FractionalCascading: catalog is not sorted");
            }
            const auto& next = layer + 1 < merged_.size() ? merged_[layer + 1] : empty;
            auto& output = merged_[layer];
            sizes_[layer] = static_cast<int>(catalog.size());
            output.reserve(catalog.size() + next.size() / 2);

            // 次の層の奇数添字だけを取り込み、マージしながら両方のリンクを付ける。
            std::size_t sampled = 1;
            for(std::size_t i = 0; i < catalog.size();){
                const T& value = catalog[i];
                while(sampled < next.size() && next[sampled].value < value){
                    output.push_back({
                        next[sampled].value, static_cast<int>(i), static_cast<int>(sampled)
                    });
                    sampled += 2;
                }
                // 次の層の lower_bound は、未処理の標本かその直前にある。
                std::size_t pos = sampled - 1;
                if(pos < next.size() && next[pos].value < value) ++pos;
                output.push_back({value, static_cast<int>(i), static_cast<int>(pos)});
                if(sampled < next.size() && !(value < next[sampled].value)) sampled += 2;
                do{
                    ++i;
                }while(i < catalog.size() && !(value < catalog[i]));
            }
            for(; sampled < next.size(); sampled += 2){
                output.push_back({
                    next[sampled].value, static_cast<int>(catalog.size()), static_cast<int>(sampled)
                });
            }
            // 重複の多い列で入力長に比例する余剰領域を残さない。
            if(output.size() < output.capacity() / 2) output.shrink_to_fit();
        }
    }

    int catalog_count() const noexcept { return static_cast<int>(sizes_.size()); }
    std::vector<int> lower_bounds(const T& value) const {
        std::vector<int> answer(sizes_.size());
        if(sizes_.empty()) return answer;
        int position = static_cast<int>(std::lower_bound(merged_[0].begin(), merged_[0].end(), value,
            [](const Entry& entry, const T& target){ return entry.value < target; }) - merged_[0].begin());
        for(int layer = 0; layer < static_cast<int>(sizes_.size()); ++layer){
            if(position == static_cast<int>(merged_[layer].size())){
                answer[layer] = sizes_[layer];
                if(layer + 1 < static_cast<int>(sizes_.size())) position = static_cast<int>(merged_[layer + 1].size());
            }else{
                answer[layer] = merged_[layer][position].current;
                position = merged_[layer][position].next;
            }
            if(layer + 1 < static_cast<int>(sizes_.size())){
                while(position > 0 && !(merged_[layer + 1][position - 1].value < value)) --position;
            }
        }
        return answer;
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_RANGE_QUERY_VALUE_QUERY_FRACTIONAL_CASCADING_HPP_INCLUDED
