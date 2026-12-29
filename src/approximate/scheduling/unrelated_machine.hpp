#ifndef CPPLIB_SRC_APPROXIMATE_SCHEDULING_UNRELATED_MACHINE_HPP_INCLUDED
#define CPPLIB_SRC_APPROXIMATE_SCHEDULING_UNRELATED_MACHINE_HPP_INCLUDED

#include <cmath>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

#include "scheduling_common.hpp"

namespace approximate::scheduling {

enum class UnrelatedMachineRule{
    min_min,
    max_min,
    sufferage,
};

template<class Time>
struct UnrelatedMachineSchedule{
    std::vector<std::size_t> machine_of_job;
    std::vector<std::vector<std::size_t>> jobs_on_machine;
    std::vector<Time> start_time;
    std::vector<Time> completion_time;
    std::vector<Time> machine_load;
    Time makespan{};
};

namespace scheduling_internal {

template<class Time>
[[nodiscard]] bool try_time_add(
    const Time& first,
    const Time& second,
    Time& result
){
    if constexpr(std::is_integral_v<Time>){
        if(second > std::numeric_limits<Time>::max() - first) return false;
        result = static_cast<Time>(first + second);
        return true;
    }else if constexpr(std::is_floating_point_v<Time>){
        result = first + second;
        return std::isfinite(result);
    }else{
        result = first + second;
        return true;
    }
}

template<class Time>
[[nodiscard]] std::size_t validate_unrelated_matrix(
    const std::vector<std::vector<Time>>& processing_time
){
    if(processing_time.empty()) return 0;
    const std::size_t machine_count = processing_time.front().size();
    if(machine_count == 0)[[unlikely]]{
        throw std::invalid_argument("unrelated-machine scheduling requires a machine");
    }
    for(const auto& row: processing_time){
        if(row.size() != machine_count)[[unlikely]]{
            throw std::invalid_argument("unrelated-machine matrix must be rectangular");
        }
        for(const Time& value: row){
            validate_nonnegative_time(
                value, "processing time must be nonnegative and finite"
            );
        }
    }
    return machine_count;
}

template<class Time>
struct UnrelatedJobChoice{
    std::size_t machine{};
    Time best_completion{};
    Time second_completion{};
    bool has_second{};
    std::size_t second_machine{};
};

template<class Time, bool TrackMachine = false>
[[nodiscard]] UnrelatedJobChoice<Time> unrelated_job_choice(
    const std::vector<Time>& processing_time,
    const std::vector<Time>& machine_load
){
    UnrelatedJobChoice<Time> choice;
    bool initialized = false;
    for(std::size_t machine = 0; machine < machine_load.size(); ++machine){
        Time completion{};
        if(!try_time_add(machine_load[machine], processing_time[machine], completion)){
            continue;
        }
        if(!initialized || completion < choice.best_completion
            || (completion == choice.best_completion && machine < choice.machine)){
            if(initialized){
                choice.second_completion = choice.best_completion;
                if constexpr(TrackMachine) choice.second_machine = choice.machine;
                choice.has_second = true;
            }
            choice.best_completion = completion;
            choice.machine = machine;
            initialized = true;
        }else if(!choice.has_second || completion < choice.second_completion){
            choice.second_completion = completion;
            if constexpr(TrackMachine) choice.second_machine = machine;
            choice.has_second = true;
        }
    }
    if(!initialized)[[unlikely]]{
        throw std::overflow_error("every completion time overflows");
    }
    return choice;
}

// Only the last assigned machine can finish later. For Min-min and Max-min
// an outdated second completion is still a lower bound on every alternative.
template<class Time>
bool refresh_unrelated_choice(
    UnrelatedJobChoice<Time>& choice,
    const std::vector<Time>& processing_time,
    const std::vector<Time>& machine_load,
    std::size_t changed,
    UnrelatedMachineRule rule
){
    if(choice.machine == changed){
        Time completion{};
        if(try_time_add(machine_load[changed], processing_time[changed], completion)
           && (!choice.has_second || completion < choice.second_completion
               || (completion == choice.second_completion && changed < choice.second_machine))){
            choice.best_completion = completion;
            return true;
        }
    }else if(rule != UnrelatedMachineRule::sufferage || !choice.has_second
             || choice.second_machine != changed){
        return false;
    }
    choice = unrelated_job_choice<Time, true>(processing_time, machine_load);
    return true;
}

template<bool Cache, class Time>
void assign_unrelated_jobs(
    const std::vector<std::vector<Time>>& processing_time,
    UnrelatedMachineRule rule,
    UnrelatedMachineSchedule<Time>& result
){
    const std::size_t job_count = processing_time.size();
    const std::size_t machine_count = result.machine_load.size();
    std::vector<unsigned char> done(job_count, 0);
    std::vector<UnrelatedJobChoice<Time>> choices;
    std::vector<long double> gaps;
    if constexpr(Cache){
        choices.resize(job_count);
        if(rule == UnrelatedMachineRule::sufferage) gaps.resize(job_count);
    }
    std::size_t changed = machine_count;
    for(std::size_t step = 0; step < job_count; ++step){
        std::size_t chosen = job_count;
        UnrelatedJobChoice<Time> chosen_choice;
        long double chosen_sufferage = -1;
        for(std::size_t job = 0; job < job_count; ++job){
            if(done[job] != 0) continue;
            bool updated = true;
            const auto& choice = [&]() -> decltype(auto){
                if constexpr(Cache){
                    auto& cached = choices[job];
                    if(step == 0){
                        cached = unrelated_job_choice<Time, true>(
                            processing_time[job], result.machine_load
                        );
                    }else{
                        updated = changed != machine_count && refresh_unrelated_choice(
                            cached, processing_time[job], result.machine_load, changed, rule
                        );
                    }
                    return cached;
                }else{
                    return unrelated_job_choice(processing_time[job], result.machine_load);
                }
            }();
            long double sufferage = std::numeric_limits<long double>::infinity();
            if(!std::is_arithmetic_v<Time> || rule == UnrelatedMachineRule::sufferage){
                if(updated){
                    if(choice.has_second){
                        sufferage = as_long_double(choice.second_completion)
                            - as_long_double(choice.best_completion);
                    }
                    if constexpr(Cache) gaps[job] = sufferage;
                }else{
                    sufferage = gaps[job];
                }
            }
            bool better = chosen == job_count;
            if(!better && rule == UnrelatedMachineRule::min_min){
                better = std::tie(choice.best_completion, job)
                    < std::tie(chosen_choice.best_completion, chosen);
            }else if(!better && rule == UnrelatedMachineRule::max_min){
                better = chosen_choice.best_completion < choice.best_completion
                    || (chosen_choice.best_completion == choice.best_completion && job < chosen);
            }else if(!better && rule == UnrelatedMachineRule::sufferage){
                better = chosen_sufferage < sufferage
                    || (chosen_sufferage == sufferage
                        && std::tie(choice.best_completion, job)
                            < std::tie(chosen_choice.best_completion, chosen));
            }
            if(better){
                chosen = job;
                chosen_choice = choice;
                chosen_sufferage = sufferage;
            }
        }
        done[chosen] = 1;
        const std::size_t machine = chosen_choice.machine;
        if constexpr(Cache){
            changed = machine;
            if constexpr(std::is_integral_v<Time>){
                if(result.machine_load[machine] == chosen_choice.best_completion){
                    changed = machine_count;
                }
            }
        }
        result.machine_of_job[chosen] = machine;
        result.start_time[chosen] = result.machine_load[machine];
        result.completion_time[chosen] = chosen_choice.best_completion;
        result.machine_load[machine] = chosen_choice.best_completion;
        result.jobs_on_machine[machine].push_back(chosen);
    }
}

}  // namespace scheduling_internal

template<class Time>
UnrelatedMachineSchedule<Time> unrelated_machine_schedule(
    const std::vector<std::vector<Time>>& processing_time,
    UnrelatedMachineRule rule
){
    using namespace scheduling_internal;
    if(rule != UnrelatedMachineRule::min_min
        && rule != UnrelatedMachineRule::max_min
        && rule != UnrelatedMachineRule::sufferage)[[unlikely]]{
        throw std::invalid_argument("unknown unrelated-machine scheduling rule");
    }
    const std::size_t job_count = processing_time.size();
    const std::size_t machine_count = validate_unrelated_matrix(processing_time);
    UnrelatedMachineSchedule<Time> result;
    result.machine_of_job.resize(job_count);
    result.start_time.resize(job_count);
    result.completion_time.resize(job_count);
    result.jobs_on_machine.resize(machine_count);
    result.machine_load.assign(machine_count, Time{});
    if(job_count == 0) return result;

    // A direct scan is cheaper for short rows. Custom types need not
    // support the monotonicity used by the cached arithmetic path.
    if(machine_count >= 8){
        assign_unrelated_jobs<std::is_arithmetic_v<Time>>(processing_time, rule, result);
    }else{
        assign_unrelated_jobs<false>(processing_time, rule, result);
    }
    for(const Time& load: result.machine_load){
        if(result.makespan < load) result.makespan = load;
    }
    return result;
}

template<class Time>
UnrelatedMachineSchedule<Time> min_min_schedule(
    const std::vector<std::vector<Time>>& processing_time
){
    return unrelated_machine_schedule(processing_time, UnrelatedMachineRule::min_min);
}

template<class Time>
UnrelatedMachineSchedule<Time> max_min_schedule(
    const std::vector<std::vector<Time>>& processing_time
){
    return unrelated_machine_schedule(processing_time, UnrelatedMachineRule::max_min);
}

template<class Time>
UnrelatedMachineSchedule<Time> sufferage_schedule(
    const std::vector<std::vector<Time>>& processing_time
){
    return unrelated_machine_schedule(processing_time, UnrelatedMachineRule::sufferage);
}

}  // namespace approximate::scheduling

#endif  // CPPLIB_SRC_APPROXIMATE_SCHEDULING_UNRELATED_MACHINE_HPP_INCLUDED
