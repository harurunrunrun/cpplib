#ifndef CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_SEQUENCE_SELECTION_MAXIMUM_NONCROSSING_BIPARTITE_SEGMENTS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_SEQUENCE_SELECTION_MAXIMUM_NONCROSSING_BIPARTITE_SEGMENTS_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <type_traits>
#include <utility>
#include <vector>

#include "../../sequence/count_bipartite_edge_crossings.hpp"

template<class Coordinate>
inline std::size_t maximum_noncrossing_bipartite_segments(
    std::vector<std::pair<Coordinate, Coordinate>> segments
){
    if constexpr(std::is_same_v<Coordinate, int>){
        bipartite_segments_detail::sort_endpoints(segments);
    }else{
        std::sort(segments.begin(), segments.end());
    }
    std::vector<Coordinate> tails;
    tails.reserve(segments.size());
    for(const auto& segment: segments){
        if(tails.empty() || !(segment.second < tails.back())){
            tails.push_back(segment.second);
        }else{
            *std::upper_bound(tails.begin(), tails.end() - 1, segment.second) = segment.second;
        }
    }
    return tails.size();
}

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_SEQUENCE_SELECTION_MAXIMUM_NONCROSSING_BIPARTITE_SEGMENTS_HPP_INCLUDED
