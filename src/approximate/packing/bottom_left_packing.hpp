#ifndef CPPLIB_SRC_APPROXIMATE_PACKING_BOTTOM_LEFT_PACKING_HPP_INCLUDED
#define CPPLIB_SRC_APPROXIMATE_PACKING_BOTTOM_LEFT_PACKING_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <tuple>
#include <utility>
#include <vector>

#include "rectangle_packing_common.hpp"

namespace approximate::packing {

namespace rectangle_packing_internal {

template<class Size>
struct BottomLeftCandidate{
    bool valid{};
    std::size_t bin{};
    Size x{};
    Size y{};
    Size width{};
    Size height{};
    bool rotated{};
};

template<class Size>
[[nodiscard]] bool bottom_left_placeable(
    const std::vector<RectanglePlacement<Size>>& placed,
    const Size& x,
    const Size& y,
    const Size& width,
    const Size& height,
    const Size& bin_width,
    const Size& bin_height
){
    if(!fits_at(x, y, width, height, bin_width, bin_height)) return false;
    for(const auto& rectangle: placed){
        if(overlaps(rectangle, x, y, width, height)) return false;
    }
    return true;
}

template<class Size>
[[nodiscard]] std::vector<std::pair<Size, Size>> bottom_left_points(
    const std::vector<RectanglePlacement<Size>>& placed
){
    std::vector<std::pair<Size, Size>> points;
    points.emplace_back(Size{}, Size{});
    points.reserve(placed.size() * 4 + 1);
    for(const auto& rectangle: placed){
        const Size right = rectangle.x + rectangle.width;
        const Size top = rectangle.y + rectangle.height;
        points.emplace_back(right, rectangle.y);
        points.emplace_back(rectangle.x, top);
        points.emplace_back(right, Size{});
        points.emplace_back(Size{}, top);
    }
    std::sort(points.begin(), points.end(), [](const auto& first, const auto& second){
        return std::tie(first.second, first.first) < std::tie(second.second, second.first);
    });
    points.erase(std::unique(points.begin(), points.end()), points.end());
    return points;
}

// The fill variant keeps each bin ordered by the left edge.
template<class Size>
[[nodiscard]] BottomLeftCandidate<Size> bottom_left_fill_candidate(
    const std::vector<RectanglePlacement<Size>>& placed,
    std::size_t bin,
    const RectangleSize<Size>& item,
    const Size& bin_width,
    const Size& bin_height,
    bool allow_rotation
){
    std::vector<Size> levels(placed.size() + 1, Size{});
    for(std::size_t i = 0; i < placed.size(); ++i){
        levels[i + 1] = placed[i].y + placed[i].height;
    }
    std::sort(levels.begin(), levels.end());
    levels.erase(std::unique(levels.begin(), levels.end()), levels.end());

    BottomLeftCandidate<Size> best;
    for(const Size& y: levels){
        for_each_orientation(item, allow_rotation,
            [&](const Size& width, const Size& height, bool rotated){
                Size x{};
                if(!fits_at(x, y, width, height, bin_width, bin_height)) return;
                for(const auto& rectangle: placed){
                    if(!(rectangle.x < x + width)) break;
                    if(!overlaps(rectangle, x, y, width, height)) continue;
                    // All positions up to (but excluding) this right edge
                    // still overlap. The edge itself is a candidate.
                    x = rectangle.x + rectangle.width;
                    if(!fits_extent(x, width, bin_width)) return;
                }
                // The unrotated orientation is considered first.
                if(!best.valid || x < best.x){
                    best = {true, bin, x, y, width, height, rotated};
                }
            }
        );
        if(best.valid) break;
    }
    return best;
}

}  // namespace rectangle_packing_internal

template<class Size>
RectanglePackingResult<Size> bottom_left_rectangle_packing(
    const std::vector<RectangleSize<Size>>& rectangles,
    const Size& bin_width,
    const Size& bin_height,
    bool allow_rotation = false,
    bool fill_holes = false
){
    using namespace rectangle_packing_internal;
    validate_rectangles(rectangles, bin_width, bin_height, allow_rotation);
    auto result = make_result<Size>(rectangles.size(), bin_width, bin_height);
    std::vector<std::vector<RectanglePlacement<Size>>> bins;

    for(std::size_t item = 0; item < rectangles.size(); ++item){
        BottomLeftCandidate<Size> chosen;
        for(std::size_t bin = 0; bin < bins.size() && !chosen.valid; ++bin){
            if(fill_holes){
                chosen = bottom_left_fill_candidate(
                    bins[bin], bin, rectangles[item], bin_width, bin_height, allow_rotation
                );
                continue;
            }
            // Points are already ordered by (y, x), with no rotation first.
            for(const auto& [x, y]: bottom_left_points(bins[bin])){
                for_each_orientation(rectangles[item], allow_rotation,
                    [&](const Size& width, const Size& height, bool rotated){
                        if(chosen.valid || !bottom_left_placeable(
                            bins[bin], x, y, width, height, bin_width, bin_height
                        )) return;
                        chosen = {true, bin, x, y, width, height, rotated};
                    }
                );
                if(chosen.valid) break;
            }
        }
        if(!chosen.valid){
            const std::size_t new_bin = bins.size();
            for_each_orientation(rectangles[item], allow_rotation,
                [&](const Size& width, const Size& height, bool rotated){
                    if(chosen.valid || width > bin_width || height > bin_height) return;
                    chosen = BottomLeftCandidate<Size>{
                        true, new_bin, Size{}, Size{}, width, height, rotated,
                    };
                }
            );
            bins.emplace_back();
        }
        const RectanglePlacement<Size> placement{
            chosen.bin,
            chosen.x,
            chosen.y,
            chosen.width,
            chosen.height,
            chosen.rotated,
        };
        auto& placed = bins[chosen.bin];
        if(fill_holes){
            const auto position = std::upper_bound(
                placed.begin(), placed.end(), chosen.x,
                [](const Size& x, const auto& rectangle){ return x < rectangle.x; }
            );
            placed.insert(position, placement);
        }else{
            placed.push_back(placement);
        }
        result.placements[item] = placement;
    }
    result.used_bin_count = bins.size();
    return result;
}

template<class Size>
RectanglePackingResult<Size> bottom_left_fill_rectangle_packing(
    const std::vector<RectangleSize<Size>>& rectangles,
    const Size& bin_width,
    const Size& bin_height,
    bool allow_rotation = false
){
    return bottom_left_rectangle_packing(
        rectangles, bin_width, bin_height, allow_rotation, true
    );
}

}  // namespace approximate::packing

#endif  // CPPLIB_SRC_APPROXIMATE_PACKING_BOTTOM_LEFT_PACKING_HPP_INCLUDED
