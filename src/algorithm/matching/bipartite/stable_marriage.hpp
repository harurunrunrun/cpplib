#ifndef CPPLIB_SRC_ALGORITHM_MATCHING_BIPARTITE_STABLE_MARRIAGE_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATCHING_BIPARTITE_STABLE_MARRIAGE_HPP_INCLUDED

#include <cstdint>
#include <limits>
#include <queue>
#include <stdexcept>
#include <vector>

struct StableMarriageResult{
    std::vector<int> proposer_match;
    std::vector<int> acceptor_match;
};

namespace stable_marriage_detail{

template<class Rank>
StableMarriageResult solve(
    const std::vector<std::vector<int>>& proposer_preferences,
    const std::vector<std::vector<int>>& acceptor_preferences
){
    const int proposer_count =
        static_cast<int>(proposer_preferences.size());
    const int acceptor_count =
        static_cast<int>(acceptor_preferences.size());
    const Rank unacceptable = std::numeric_limits<Rank>::max();
    std::vector<Rank> rank(
        static_cast<std::size_t>(acceptor_count) * proposer_count,
        unacceptable
    );
    const auto rank_index = [proposer_count](int acceptor, int proposer){
        return static_cast<std::size_t>(acceptor) * proposer_count + proposer;
    };
    for(int acceptor = 0; acceptor < acceptor_count; ++acceptor){
        const auto& preference =
            acceptor_preferences[static_cast<std::size_t>(acceptor)];
        for(int index = 0; index < static_cast<int>(preference.size()); ++index){
            int proposer = preference[static_cast<std::size_t>(index)];
            if(proposer < 0 || proposer_count <= proposer
                || rank[rank_index(acceptor, proposer)] != unacceptable)
                [[unlikely]]{
                throw std::runtime_error(
                    "library assertion fault: invalid preference "
                    "(stable_marriage)."
                );
            }
            rank[rank_index(acceptor, proposer)] = static_cast<Rank>(index);
        }
    }
    std::vector<int> seen(static_cast<std::size_t>(acceptor_count), -1);
    for(int proposer = 0; proposer < proposer_count; ++proposer){
        const auto& preference =
            proposer_preferences[static_cast<std::size_t>(proposer)];
        for(int acceptor: preference){
            if(acceptor < 0 || acceptor_count <= acceptor
                || seen[static_cast<std::size_t>(acceptor)] == proposer)
                [[unlikely]]{
                throw std::runtime_error(
                    "library assertion fault: invalid preference "
                    "(stable_marriage)."
                );
            }
            seen[static_cast<std::size_t>(acceptor)] = proposer;
        }
    }
    StableMarriageResult result{
        std::vector<int>(static_cast<std::size_t>(proposer_count), -1),
        std::vector<int>(static_cast<std::size_t>(acceptor_count), -1)
    };
    std::vector<std::size_t> next(
        static_cast<std::size_t>(proposer_count), 0
    );
    std::queue<int> free;
    for(int proposer = 0; proposer < proposer_count; ++proposer){
        free.push(proposer);
    }
    while(!free.empty()){
        int proposer = free.front();
        free.pop();
        const auto& preference =
            proposer_preferences[static_cast<std::size_t>(proposer)];
        while(next[static_cast<std::size_t>(proposer)] < preference.size()){
            int acceptor = preference[
                next[static_cast<std::size_t>(proposer)]++
            ];
            Rank proposer_rank = rank[rank_index(acceptor, proposer)];
            if(proposer_rank == unacceptable) continue;
            int previous =
                result.acceptor_match[static_cast<std::size_t>(acceptor)];
            if(previous == -1
                || proposer_rank < rank[rank_index(acceptor, previous)]){
                result.proposer_match[static_cast<std::size_t>(proposer)] =
                    acceptor;
                result.acceptor_match[static_cast<std::size_t>(acceptor)] =
                    proposer;
                if(previous != -1){
                    result.proposer_match[static_cast<std::size_t>(previous)] =
                        -1;
                    free.push(previous);
                }
                break;
            }
        }
    }
    return result;
}

}  // namespace stable_marriage_detail

inline StableMarriageResult stable_marriage(
    const std::vector<std::vector<int>>& proposer_preferences,
    const std::vector<std::vector<int>>& acceptor_preferences
){
    if(proposer_preferences.size()
        <= std::numeric_limits<std::uint16_t>::max()){
        return stable_marriage_detail::solve<std::uint16_t>(
            proposer_preferences, acceptor_preferences
        );
    }
    return stable_marriage_detail::solve<std::uint32_t>(
        proposer_preferences, acceptor_preferences
    );
}

#endif  // CPPLIB_SRC_ALGORITHM_MATCHING_BIPARTITE_STABLE_MARRIAGE_HPP_INCLUDED
