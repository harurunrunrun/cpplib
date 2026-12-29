#ifndef CPPLIB_SRC_ALGORITHM_OTHER_SCHEDULING_ROUND_ROBIN_COMPLETION_TIMES_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_SCHEDULING_ROUND_ROBIN_COMPLETION_TIMES_HPP_INCLUDED

#include "../../../structure/array/static_or_vector.hpp"

#include <algorithm>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../../../structure/fenwick_tree/fenwick_tree.hpp"

template<int MAX_TASKS = -1>
std::vector<long long> round_robin_completion_times(
    const std::vector<long long>& processing_times
){
    const int task_count = cpplib_detail::checked_int_size(processing_times.size());
    std::vector<std::pair<long long, int>> tasks;
    tasks.reserve(processing_times.size());
    for(int index = 0; index < task_count; ++index){
        const long long time = processing_times[static_cast<std::size_t>(index)];
        if(time <= 0)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: processing time must be positive "
                "(round_robin_completion_times)."
            );
        }
        tasks.emplace_back(time, index);
    }
    if(!std::is_sorted(tasks.begin(), tasks.end())){
        std::sort(tasks.begin(), tasks.end());
    }

    auto finished = std::make_unique<FenwickTree<int, MAX_TASKS>>(task_count);
    std::vector<long long> answer(processing_times.size());
    long long completed_work = 0;
    int remaining = task_count;
    // Equal processing times finish in index order. Every earlier task
    // has done all its work; the rest have run for time - 1 full rounds.
    for(const auto& [time, index]: tasks){
        const int rank = index + 1 - finished->prefix_sum(index);
        answer[static_cast<std::size_t>(index)] =
            completed_work + (time - 1) * remaining + rank;
        completed_work += time;
        --remaining;
        finished->add(index, 1);
    }
    return answer;
}

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_SCHEDULING_ROUND_ROBIN_COMPLETION_TIMES_HPP_INCLUDED
