#ifndef CPPLIB_SRC_STRUCTURE_RANGE_QUERY_EXTREMA_RANGE_LINEAR_ADD_MIN_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_RANGE_QUERY_EXTREMA_RANGE_LINEAR_ADD_MIN_HPP_INCLUDED

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

class RangeLinearAddMin{
    struct HullVertex{
        int index, points_from_previous;
        std::int64_t minimum_slope = 0;
    };
    struct Block{
        int l, r;
        int hull_size = 0;
        int first_minimum = -1;
        std::int64_t slope = 0, offset = 0;
    };
    std::vector<std::int64_t> values;
    std::vector<HullVertex> hull_vertices;
    std::vector<Block> blocks;
    int width;
    std::uint64_t narrow_span_limit;

    template<class Wide>
    void rebuild_hull(Block& block){
        auto* hull = hull_vertices.data() + block.l;
        int used = 0;
        for(int i = block.l; i < block.r; ++i){
            int points = 1;
            while(used >= 2){
                const int first = hull[used - 2].index, middle = hull[used - 1].index;
                const Wide cross =
                    (middle - first) * (static_cast<Wide>(values[i]) - values[first])
                    - (i - first) * (static_cast<Wide>(values[middle]) - values[first]);
                if(cross > 0) break;
                // 同一直線上の点を除き、辺に含まれる点の数だけを持つ。
                if(cross == 0) points += hull[used - 1].points_from_previous;
                else points = 1;
                --used;
            }
            hull[used].index = i;
            hull[used++].points_from_previous = points;
        }
        block.hull_size = used;
        block.first_minimum = -1;
    }

    void rebuild(Block& block){
        std::int64_t lowest = values[block.l], highest = lowest;
        for(int i = block.l + 1; i < block.r; ++i){
            lowest = std::min(lowest, values[i]);
            highest = std::max(highest, values[i]);
        }
        const auto span = static_cast<std::uint64_t>(highest) - static_cast<std::uint64_t>(lowest);
        // Each term is at most width * span. Allow room to subtract them.
        if(span <= narrow_span_limit) rebuild_hull<std::int64_t>(block);
        else rebuild_hull<__int128>(block);
    }

    void build_thresholds(Block& block){
        auto* hull = hull_vertices.data() + block.l;
        block.first_minimum = 0;
        constexpr auto maximum = static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
        for(int vertex = 0; vertex + 1 < block.hull_size; ++vertex){
            const int a = hull[vertex].index, b = hull[vertex + 1].index;
            const auto distance = static_cast<std::uint64_t>(b - a);
            const auto left = static_cast<std::uint64_t>(values[a]);
            const auto right = static_cast<std::uint64_t>(values[b]);
            // The left vertex wins once slope >= ceil((values[a] - values[b]) / distance).
            if(values[a] < values[b]){
                const auto magnitude = (right - left) / distance;
                hull[vertex].minimum_slope = magnitude > maximum
                    ? std::numeric_limits<std::int64_t>::min() : -static_cast<std::int64_t>(magnitude);
            }else{
                const auto difference = left - right;
                const auto threshold = difference / distance + (difference % distance != 0);
                if(threshold > maximum) block.first_minimum = vertex + 1;
                else hull[vertex].minimum_slope = static_cast<std::int64_t>(threshold);
            }
        }
    }

    static std::int64_t shifted(std::int64_t value, int index, std::int64_t slope, std::int64_t offset){
        return static_cast<std::int64_t>(value + static_cast<__int128>(slope) * index + offset);
    }

    std::int64_t at(const Block& block, int i) const{
        return shifted(values[i], i, block.slope, block.offset);
    }

    void apply_progression(int begin, int end, std::uint64_t slope, std::uint64_t offset){
        if(slope == 0 && offset == 0) return;
        auto addend = slope * static_cast<std::uint64_t>(begin) + offset;
        for(int i = begin; i < end; ++i){
            values[i] = static_cast<std::int64_t>(static_cast<std::uint64_t>(values[i]) + addend);
            addend += slope;
        }
    }

    void check(int l, int r) const{
        if(l < 0 || l > r || r > size()) throw std::out_of_range("linear minimum interval");
    }

    template<class Blocks, class Full, class Partial>
    static void visit_blocks(Blocks& blocks, int width, int l, int r, Full full, Partial partial){
        int first = l / width;
        if(l != blocks[first].l){
            const int end = std::min(r, blocks[first].r);
            partial(blocks[first], l, end);
            if(end == r) return;
            ++first;
        }
        const int last = (r - 1) / width;
        const bool tail = r != blocks[last].r;
        const int end = last + !tail;
        for(int id = first; id < end; ++id) full(blocks[id]);
        if(tail) partial(blocks[last], blocks[last].l, r);
    }

    int hull_minimum(const Block& block, const HullVertex* hull) const{
        const auto search = [&](int lo, const auto& left_wins){
            int hi = block.hull_size - 1;
            while(lo < hi){
                const int mid = lo + (hi - lo) / 2;
                if(left_wins(mid)) hi = mid;
                else lo = mid + 1;
            }
            return lo;
        };
        if(block.first_minimum >= 0){
            return search(block.first_minimum,
                [&](int mid){ return block.slope >= hull[mid].minimum_slope; });
        }
        return search(0, [&](int mid){
            const int a = hull[mid].index, b = hull[mid + 1].index;
            return static_cast<__int128>(values[b]) - values[a]
                + static_cast<__int128>(block.slope) * (b - a) >= 0;
        });
    }

    template<bool Count>
    std::pair<std::int64_t, int> query(int l, int r) const{
        check(l, r);
        if(l == r) throw std::invalid_argument("empty linear minimum interval");
        std::int64_t answer = std::numeric_limits<std::int64_t>::max();
        int count = 0;
        const auto accept = [&](std::int64_t value, int multiplicity){
            if constexpr(Count){
                if(value < answer){
                    answer = value;
                    count = multiplicity;
                }else if(value == answer) count += multiplicity;
            }else answer = std::min(answer, value);
        };
        visit_blocks(blocks, width, l, r, [&](const Block& block){
            const auto* hull = hull_vertices.data() + block.l;
            const int best = hull_minimum(block, hull);
            const auto value = at(block, hull[best].index);
            int multiplicity = 1;
            if constexpr(Count){
                const int next = best + 1;
                if(next < block.hull_size && at(block, hull[next].index) == value){
                    multiplicity += hull[next].points_from_previous;
                }
            }
            accept(value, multiplicity);
        }, [&](const Block& block, int begin, int end){
            for(int i = begin; i < end; ++i) accept(at(block, i), 1);
        });
        return {answer, count};
    }

public:
    explicit RangeLinearAddMin(const std::vector<std::int64_t>& a): values(a), hull_vertices(a.size()),
        width(std::max(1, static_cast<int>(std::sqrt(a.size())))),
        narrow_span_limit(static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) /
            (2 * static_cast<std::uint64_t>(width))){
        for(int l = 0; l < size();){
            const int r = l + std::min(width, size() - l);
            blocks.push_back({l, r});
            rebuild(blocks.back());
            l = r;
        }
    }

    int size() const{ return static_cast<int>(values.size()); }

    void add(int l, int r, std::int64_t slope, std::int64_t offset){
        check(l, r);
        if(l == r) return;
        visit_blocks(blocks, width, l, r, [&](Block& block){
            if(slope != 0 && block.first_minimum == -1) build_thresholds(block);
            block.slope += slope;
            block.offset += offset;
        }, [&](Block& block, int begin, int end){
            const auto pending_slope = static_cast<std::uint64_t>(block.slope);
            const auto pending_offset = static_cast<std::uint64_t>(block.offset);
            // Combine the pending and new updates before writing the intersection.
            apply_progression(block.l, begin, pending_slope, pending_offset);
            apply_progression(begin, end, pending_slope + static_cast<std::uint64_t>(slope),
                pending_offset + static_cast<std::uint64_t>(offset));
            apply_progression(end, block.r, pending_slope, pending_offset);
            block.slope = block.offset = 0;
            rebuild(block);
        });
    }

    std::pair<std::int64_t, int> minimum_with_count(int l, int r) const{
        return query<true>(l, r);
    }

    std::int64_t minimum(int l, int r) const{ return query<false>(l, r).first; }
};

#endif  // CPPLIB_SRC_STRUCTURE_RANGE_QUERY_EXTREMA_RANGE_LINEAR_ADD_MIN_HPP_INCLUDED
