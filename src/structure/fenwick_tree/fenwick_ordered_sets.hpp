#ifndef CPPLIB_SRC_STRUCTURE_FENWICK_TREE_FENWICK_ORDERED_SETS_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_FENWICK_TREE_FENWICK_ORDERED_SETS_HPP_INCLUDED

#include <algorithm>
#include <bit>
#include <cstddef>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

template<class Value>
class FenwickOrderedSets{
    int n_;
    std::vector<Value> coordinates_;
    std::vector<std::size_t> coordinate_offsets_;
    std::vector<int> bit_;
    std::vector<std::size_t> bit_offsets_;

    void add_bit(int node, std::size_t position, int delta){
        const std::size_t begin = bit_offsets_[node];
        const std::size_t size = bit_offsets_[node + 1] - begin;
        for(++position; position < size; position += position & -position){
            bit_[begin + position] += delta;
        }
    }
    int sum_bit(int node, std::size_t right) const {
        const std::size_t begin = bit_offsets_[node];
        int result = 0;
        for(; right > 0; right -= right & -right){
            result += bit_[begin + right];
        }
        return result;
    }

    int count_until(int& p, int limit, const Value& value) const {
        int result = 0;
        for(; p > limit; p -= p & -p){
            const auto begin = coordinates_.begin() + coordinate_offsets_[p];
            const auto end = coordinates_.begin() + coordinate_offsets_[p + 1];
            const std::size_t count = static_cast<std::size_t>(
                std::lower_bound(begin, end, value) - begin
            );
            result += sum_bit(p, count);
        }
        return result;
    }

public:
    FenwickOrderedSets(int n, const std::vector<std::pair<int, Value>>& possible_updates)
        : n_(n){
        if(n < 0) throw std::invalid_argument("FenwickOrderedSets: negative size");
        std::vector<std::size_t> counts(static_cast<std::size_t>(n) + 1);
        for(const auto& [position, value]: possible_updates){
            if(position < 0 || position >= n_) throw std::out_of_range("FenwickOrderedSets: invalid position");
            for(int p = position + 1; p <= n_; p += p & -p){
                ++counts[p];
            }
        }
        coordinate_offsets_.assign(static_cast<std::size_t>(n_) + 2, 0);
        for(int p = 0; p <= n_; ++p){
            coordinate_offsets_[p + 1] = coordinate_offsets_[p] + counts[p];
        }
        if constexpr(std::is_default_constructible_v<Value>){
            coordinates_.resize(coordinate_offsets_.back());
            std::vector<std::size_t> cursor = coordinate_offsets_;
            for(const auto& [position, value]: possible_updates){
                for(int p = position + 1; p <= n_; p += p & -p){
                    coordinates_[cursor[p]++] = value;
                }
            }

            std::vector<std::size_t> compact_offsets(
                static_cast<std::size_t>(n_) + 2
            );
            std::size_t source = 0;
            std::size_t write = 0;
            for(int p = 0; p <= n_; ++p){
                compact_offsets[p] = write;
                const std::size_t end = source + counts[p];
                std::sort(
                    coordinates_.begin() + source, coordinates_.begin() + end
                );
                const auto unique_end = std::unique(
                    coordinates_.begin() + source, coordinates_.begin() + end
                );
                const std::size_t unique_position = static_cast<std::size_t>(
                    unique_end - coordinates_.begin()
                );
                for(std::size_t read = source; read < unique_position; ++read){
                    if(write != read){
                        coordinates_[write] = std::move(coordinates_[read]);
                    }
                    ++write;
                }
                source = end;
            }
            compact_offsets[n_ + 1] = write;
            coordinates_.resize(write);
            coordinate_offsets_ = std::move(compact_offsets);
        }else{
            std::vector<std::size_t> update_indices(
                coordinate_offsets_.back()
            );
            std::vector<std::size_t> cursor = coordinate_offsets_;
            for(std::size_t index = 0;
                index < possible_updates.size(); ++index){
                const int position = possible_updates[index].first;
                for(int p = position + 1; p <= n_; p += p & -p){
                    update_indices[cursor[p]++] = index;
                }
            }
            std::vector<std::size_t> compact_offsets(
                static_cast<std::size_t>(n_) + 2
            );
            coordinates_.reserve(update_indices.size());
            for(int p = 0; p <= n_; ++p){
                compact_offsets[p] = coordinates_.size();
                const std::size_t begin = coordinate_offsets_[p];
                const std::size_t end = coordinate_offsets_[p + 1];
                for(std::size_t position = begin; position < end; ++position){
                    coordinates_.push_back(
                        possible_updates[update_indices[position]].second
                    );
                }
                auto group_begin = coordinates_.begin() + compact_offsets[p];
                std::sort(group_begin, coordinates_.end());
                coordinates_.erase(
                    std::unique(group_begin, coordinates_.end()),
                    coordinates_.end()
                );
            }
            compact_offsets[n_ + 1] = coordinates_.size();
            coordinate_offsets_ = std::move(compact_offsets);
        }

        bit_offsets_.assign(static_cast<std::size_t>(n_) + 2, 0);
        std::size_t bit_size = 0;
        for(int p = 1; p <= n_; ++p){
            bit_offsets_[p] = bit_size;
            bit_size += coordinate_offsets_[p + 1] -
                coordinate_offsets_[p] + 1;
        }
        bit_offsets_[n_ + 1] = bit_size;
        bit_.assign(bit_size, 0);
    }
    int size() const noexcept { return n_; }
    void add(int position, const Value& value, int delta = 1){
        if(position < 0 || position >= n_) throw std::out_of_range("FenwickOrderedSets: invalid position");
        for(int p = position + 1; p <= n_; p += p & -p){
            const auto begin = coordinates_.begin() + coordinate_offsets_[p];
            const auto end = coordinates_.begin() + coordinate_offsets_[p + 1];
            const auto it = std::lower_bound(begin, end, value);
            if(it == end || *it != value)
                throw std::invalid_argument("FenwickOrderedSets: value was not registered");
            add_bit(p, static_cast<std::size_t>(it - begin), delta);
        }
    }
    int prefix_count_less(int right, const Value& value) const {
        if(right < 0 || right > n_) throw std::out_of_range("FenwickOrderedSets: invalid range");
        return count_until(right, 0, value);
    }
    int count_less(int left, int right, const Value& value) const {
        if(left < 0 || left > right || right > n_) throw std::out_of_range("FenwickOrderedSets: invalid range");
        if(static_cast<unsigned>(left) < std::bit_floor(static_cast<unsigned>(right))){
            return prefix_count_less(right, value) - prefix_count_less(left, value);
        }
        // Clearing the low bits of right until right <= left leaves their
        // common high bits. Both prefix walks cancel from that node on.
        const int result = count_until(right, left, value);
        return result - count_until(left, right, value);
    }
    int count(int left, int right, const Value& lower, const Value& upper) const {
        if(upper < lower) throw std::invalid_argument("FenwickOrderedSets: invalid value range");
        return count_less(left, right, upper) - count_less(left, right, lower);
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_FENWICK_TREE_FENWICK_ORDERED_SETS_HPP_INCLUDED
