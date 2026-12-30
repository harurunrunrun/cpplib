#ifndef CPPLIB_SRC_APPROXIMATE_SCHEDULING_FLOW_SHOP_HPP_INCLUDED
#define CPPLIB_SRC_APPROXIMATE_SCHEDULING_FLOW_SHOP_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <numeric>
#include <stdexcept>
#include <type_traits>
#include <vector>

namespace approximate::scheduling {

namespace scheduling_internal {

template<class Time>
void append_flow_shop_job(
    std::vector<Time>& completion,
    const std::vector<Time>& duration
){
    completion[0] = completion[0] + duration[0];
    for(std::size_t machine = 1; machine < duration.size(); ++machine){
        if(completion[machine] < completion[machine - 1]){
            completion[machine] = completion[machine - 1];
        }
        completion[machine] = completion[machine] + duration[machine];
    }
}

}  // namespace scheduling_internal

template<class Time>
Time flow_shop_makespan(
    const std::vector<std::vector<Time>>& processing_time,
    const std::vector<std::size_t>& order
){
    std::vector<unsigned char> used(processing_time.size(), 0);
    for(const std::size_t job: order){
        if(job >= processing_time.size() || used[job] != 0)[[unlikely]]{
            throw std::invalid_argument(
                "flow-shop order contains an invalid or duplicate job"
            );
        }
        used[job] = 1;
    }
    const std::size_t machine_count = processing_time.empty()
        ? 0
        : processing_time.front().size();
    for(const auto& job: processing_time){
        if(job.size() != machine_count)[[unlikely]]{
            throw std::invalid_argument("flow-shop matrix must be rectangular");
        }
        for(const Time& duration: job){
            if(duration < Time{})[[unlikely]]{
                throw std::invalid_argument("processing time must be nonnegative");
            }
        }
    }
    if(machine_count == 0) return Time{};
    std::vector<Time> completion(machine_count, Time{});
    for(const std::size_t job: order){
        scheduling_internal::append_flow_shop_job(completion, processing_time[job]);
    }
    return completion.back();
}

template<class Time>
std::vector<std::size_t> johnson_two_machine_order(
    const std::vector<Time>& first_machine,
    const std::vector<Time>& second_machine
){
    if(first_machine.size() != second_machine.size())[[unlikely]]{
        throw std::invalid_argument("Johnson inputs have different sizes");
    }
    std::vector<std::size_t> early;
    std::vector<std::size_t> late;
    early.reserve(first_machine.size());
    late.reserve(first_machine.size());
    for(std::size_t job = 0; job < first_machine.size(); ++job){
        if(first_machine[job] < Time{} || second_machine[job] < Time{})[[unlikely]]{
            throw std::invalid_argument("processing time must be nonnegative");
        }
        if(first_machine[job] <= second_machine[job]){
            early.push_back(job);
        }else{
            late.push_back(job);
        }
    }
    std::stable_sort(early.begin(), early.end(), [&](std::size_t first, std::size_t second){
        return first_machine[first] < first_machine[second];
    });
    std::stable_sort(late.begin(), late.end(), [&](std::size_t first, std::size_t second){
        return second_machine[second] < second_machine[first];
    });
    early.insert(early.end(), late.begin(), late.end());
    return early;
}

template<class Time>
std::vector<std::size_t> neh_flow_shop_order(
    const std::vector<std::vector<Time>>& processing_time
){
    const std::size_t job_count = processing_time.size();
    if(job_count == 0) return {};
    const std::size_t machine_count = processing_time.front().size();
    std::vector<Time> total(job_count, Time{});
    for(std::size_t job = 0; job < job_count; ++job){
        if(processing_time[job].size() != machine_count)[[unlikely]]{
            throw std::invalid_argument("flow-shop matrix must be rectangular");
        }
        for(const Time& duration: processing_time[job]){
            if(duration < Time{})[[unlikely]]{
                throw std::invalid_argument("processing time must be nonnegative");
            }
            total[job] = total[job] + duration;
        }
    }
    std::vector<std::size_t> jobs(job_count);
    std::iota(jobs.begin(), jobs.end(), std::size_t{0});
    if(machine_count == 0){
        std::reverse(jobs.begin(), jobs.end());
        return jobs;
    }
    std::stable_sort(jobs.begin(), jobs.end(), [&](std::size_t first, std::size_t second){
        return total[second] < total[first];
    });

    if constexpr(std::is_integral_v<Time>){
        // Every position ties on a single machine, so each job goes first.
        if(machine_count == 1){
            std::reverse(jobs.begin(), jobs.end());
            return jobs;
        }
    }
    using scheduling_internal::append_flow_shop_job;
    std::vector<Time> prefix(machine_count), completion(machine_count);
    std::vector<std::vector<Time>> tail;
    std::vector<std::size_t> order;
    order.reserve(job_count);
    for(const std::size_t job: jobs){
        if constexpr(std::is_integral_v<Time>){
            // Taillard's tail[p][m]: longest path from job order[p] on
            // machine m to the end. The new last row is the empty suffix.
            tail.emplace_back(machine_count, Time{});
            for(std::size_t p = order.size(); p-- > 0; ){
                Time remaining{};
                for(std::size_t m = machine_count; m-- > 0; ){
                    if(remaining < tail[p + 1][m]) remaining = tail[p + 1][m];
                    remaining = remaining + processing_time[order[p]][m];
                    tail[p][m] = remaining;
                }
            }
        }
        std::fill(prefix.begin(), prefix.end(), Time{});
        std::size_t best_position = 0;
        Time best_makespan{};
        for(std::size_t p = 0; p <= order.size(); ++p){
            completion = prefix;
            append_flow_shop_job(completion, processing_time[job]);
            Time value{};
            if constexpr(std::is_integral_v<Time>){
                // Each path crosses from the inserted job to the suffix on one machine.
                for(std::size_t m = 0; m < machine_count; ++m){
                    const Time path = completion[m] + tail[p][m];
                    if(value < path) value = path;
                }
            }else{
                // Keep the original addition order for non-associative arithmetic.
                for(std::size_t i = p; i < order.size(); ++i){
                    append_flow_shop_job(completion, processing_time[order[i]]);
                }
                value = completion.back();
            }
            if(p == 0 || value < best_makespan){
                best_makespan = value;
                best_position = p;
            }
            if(p < order.size()){
                append_flow_shop_job(prefix, processing_time[order[p]]);
            }
        }
        order.insert(order.begin() + best_position, job);
    }
    return order;
}

}  // namespace approximate::scheduling

#endif  // CPPLIB_SRC_APPROXIMATE_SCHEDULING_FLOW_SHOP_HPP_INCLUDED
