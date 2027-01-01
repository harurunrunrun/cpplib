#ifndef CPPLIB_SRC_APPROXIMATE_CONSTRAINT_SAT_LOCAL_SEARCH_HPP_INCLUDED
#define CPPLIB_SRC_APPROXIMATE_CONSTRAINT_SAT_LOCAL_SEARCH_HPP_INCLUDED

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <random>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include "cnf.hpp"

namespace approximate::constraint {

struct SatSearchResult {
    BooleanAssignment assignment;
    std::size_t satisfied_clauses = 0;
    std::size_t steps = 0;
    std::size_t restarts = 0;
    bool found = false;
};

[[nodiscard]] inline bool is_valid_sat_search_result(
    const CnfFormula& formula,
    const SatSearchResult& result
){
    if(result.assignment.size() != formula.variable_count()) return false;
    for(const unsigned char value : result.assignment){
        if(value > 1) return false;
    }
    const std::size_t actual = formula.satisfied_clause_count(result.assignment);
    return actual == result.satisfied_clauses
        && result.found == (actual == formula.clause_count());
}

inline void validate_sat_search_result(
    const CnfFormula& formula,
    const SatSearchResult& result
){
    if(!is_valid_sat_search_result(formula, result)){
        throw std::invalid_argument("SAT local-search result is inconsistent");
    }
}

namespace detail {

[[nodiscard]] inline std::size_t sat_variable_index(CnfLiteral literal){
    const std::uint64_t magnitude = literal < 0
        ? static_cast<std::uint64_t>(-(literal + 1)) + std::uint64_t{1}
        : static_cast<std::uint64_t>(literal);
    return static_cast<std::size_t>(magnitude - 1);
}

[[nodiscard]] inline bool raw_clause_satisfied(
    const CnfFormula::Clause& clause,
    std::span<const unsigned char> assignment
){
    for(const CnfLiteral literal : clause){
        const bool value = assignment[sat_variable_index(literal)] != 0;
        if((literal > 0 && value) || (literal < 0 && !value)) return true;
    }
    return false;
}

[[nodiscard]] inline bool has_empty_clause(const CnfFormula& formula){
    for(const CnfFormula::Clause& clause : formula.clauses()){
        if(clause.empty()) return true;
    }
    return false;
}

inline void checked_increment(std::size_t& value, const char* message){
    if(value == std::numeric_limits<std::size_t>::max()){
        throw std::overflow_error(message);
    }
    ++value;
}

template<class UniformRandomBitGenerator>
[[nodiscard]] BooleanAssignment random_boolean_assignment(
    std::size_t variable_count,
    UniformRandomBitGenerator& generator
){
    std::bernoulli_distribution bit(0.5);
    BooleanAssignment assignment(variable_count);
    for(unsigned char& value : assignment){
        value = static_cast<unsigned char>(bit(generator));
    }
    return assignment;
}

inline void consider_assignment(
    const CnfFormula& formula,
    const BooleanAssignment& assignment,
    std::size_t score,
    SatSearchResult& result
){
    if(score > result.satisfied_clauses){
        result.assignment = assignment;
        result.satisfied_clauses = score;
    }
    result.found = result.satisfied_clauses == formula.clause_count();
}

[[nodiscard]] inline std::size_t score_after_flip(
    const CnfFormula& formula,
    BooleanAssignment& assignment,
    std::size_t variable
){
    assignment[variable] ^= static_cast<unsigned char>(1);
    const std::size_t score = formula.satisfied_clause_count(assignment);
    assignment[variable] ^= static_cast<unsigned char>(1);
    return score;
}

// Per clause, the distinct variables with their positive and negative
// occurrence counts; used by gsat to evaluate all flips in O(V + L).
struct ClauseOccurrence {
    std::size_t variable;
    std::size_t positive;
    std::size_t negative;
};

[[nodiscard]] inline std::vector<std::vector<ClauseOccurrence>>
clause_occurrences(const CnfFormula& formula){
    constexpr std::size_t none = std::numeric_limits<std::size_t>::max();
    std::vector<std::size_t> slot(formula.variable_count(), none);
    std::vector<std::vector<ClauseOccurrence>> result;
    result.reserve(formula.clause_count());
    for(const CnfFormula::Clause& clause : formula.clauses()){
        std::vector<ClauseOccurrence> entries;
        for(const CnfLiteral literal : clause){
            const std::size_t variable = sat_variable_index(literal);
            if(slot[variable] == none){
                slot[variable] = entries.size();
                entries.push_back(ClauseOccurrence{variable, 0, 0});
            }
            ClauseOccurrence& entry = entries[slot[variable]];
            if(literal > 0) ++entry.positive;
            else ++entry.negative;
        }
        for(const ClauseOccurrence& entry : entries) slot[entry.variable] = none;
        result.push_back(std::move(entries));
    }
    return result;
}

// gain[v] = (satisfied clauses after flipping v) - (satisfied clauses now).
inline void flip_gains(
    const std::vector<std::vector<ClauseOccurrence>>& occurrences,
    const BooleanAssignment& assignment,
    std::vector<long long>& gain
){
    std::fill(gain.begin(), gain.end(), 0LL);
    for(const std::vector<ClauseOccurrence>& entries : occurrences){
        std::size_t true_count = 0;
        for(const ClauseOccurrence& entry : entries){
            true_count += assignment[entry.variable] != 0
                ? entry.positive : entry.negative;
        }
        const long long before = true_count > 0 ? 1 : 0;
        for(const ClauseOccurrence& entry : entries){
            const bool value = assignment[entry.variable] != 0;
            const std::size_t after = true_count
                - (value ? entry.positive : entry.negative)
                + (value ? entry.negative : entry.positive);
            gain[entry.variable] += (after > 0 ? 1 : 0) - before;
        }
    }
}

[[nodiscard]] inline std::size_t break_count_after_flip(
    const CnfFormula& formula,
    BooleanAssignment& assignment,
    std::size_t variable
){
    std::size_t result = 0;
    for(const CnfFormula::Clause& clause : formula.clauses()){
        const bool before = raw_clause_satisfied(clause, assignment);
        assignment[variable] ^= static_cast<unsigned char>(1);
        const bool after = raw_clause_satisfied(clause, assignment);
        assignment[variable] ^= static_cast<unsigned char>(1);
        if(before && !after) ++result;
    }
    return result;
}

[[nodiscard]] inline std::vector<std::size_t> clause_variables(
    const CnfFormula::Clause& clause
){
    std::vector<std::size_t> variables;
    variables.reserve(clause.size());
    for(const CnfLiteral literal : clause){
        variables.push_back(sat_variable_index(literal));
    }
    std::sort(variables.begin(), variables.end());
    variables.erase(std::unique(variables.begin(), variables.end()), variables.end());
    return variables;
}

[[nodiscard]] inline SatSearchResult initial_sat_result(const CnfFormula& formula){
    SatSearchResult result;
    result.assignment.assign(formula.variable_count(), 0);
    result.satisfied_clauses = formula.satisfied_clause_count(result.assignment);
    result.found = result.satisfied_clauses == formula.clause_count();
    return result;
}

// For each variable keep one entry per incident clause, including both
// polarities. Repeated literals and tautologies must be flipped together.
class SatFlipIndex {
    struct Occurrence {
        std::size_t clause;
        std::size_t positive;
        std::size_t negative;

        // Remove all currently true copies before adding the opposite polarity.
        [[nodiscard]] std::size_t after_flip(std::size_t count, bool value) const {
            return count - (value ? positive : negative) + (value ? negative : positive);
        }
    };
    std::vector<std::vector<Occurrence>> incident;
    std::vector<std::size_t> true_count;
    std::vector<std::size_t> unsatisfied;
    const std::size_t update_limit;

    std::size_t rebuild(){
        // Build a one-based Fenwick tree of unsatisfied flags in linear time.
        std::size_t score = 0;
        std::fill(unsatisfied.begin(), unsatisfied.end(), 0);
        for(std::size_t i = 1; i < unsatisfied.size(); ++i){
            if(true_count[i - 1] == 0) ++unsatisfied[i];
            else ++score;
            const std::size_t parent = i + (i & -i);
            if(parent < unsatisfied.size()) unsatisfied[parent] += unsatisfied[i];
        }
        return score;
    }

public:
    explicit SatFlipIndex(const CnfFormula& formula)
        : incident(formula.variable_count()), true_count(formula.clause_count()),
          unsatisfied(formula.clause_count() + 1),
          update_limit(formula.clause_count() / std::bit_width(unsatisfied.size())){
        for(std::size_t i = 0; i < formula.clause_count(); ++i){
            for(const CnfLiteral literal : formula.clauses()[i]){
                auto& entries = incident[sat_variable_index(literal)];
                if(entries.empty() || entries.back().clause != i){
                    entries.push_back({i, 0, 0});
                }
                if(literal > 0) ++entries.back().positive;
                else ++entries.back().negative;
            }
        }
    }

    std::size_t reset(const BooleanAssignment& assignment){
        std::fill(true_count.begin(), true_count.end(), 0);
        for(std::size_t v = 0; v < incident.size(); ++v){
            for(const auto& entry : incident[v]){
                true_count[entry.clause] += assignment[v] ? entry.positive : entry.negative;
            }
        }
        return rebuild();
    }

    // Match the original increasing clause order for the same random rank.
    [[nodiscard]] std::size_t select(std::size_t rank) const {
        std::size_t index = 0;
        for(std::size_t bit = std::bit_floor(true_count.size()); bit != 0; bit >>= 1){
            const std::size_t next = index + bit;
            if(next < unsatisfied.size() && unsatisfied[next] <= rank){
                index = next;
                rank -= unsatisfied[next];
            }
        }
        return index;
    }

    [[nodiscard]] std::size_t breaks(std::size_t variable, bool value) const {
        std::size_t count = 0;
        for(const auto& entry : incident[variable]){
            const std::size_t before = true_count[entry.clause];
            if(before != 0 && entry.after_flip(before, value) == 0) ++count;
        }
        return count;
    }

    void flip(std::size_t variable, bool value, std::size_t& score){
        // When many clauses share this variable, cap the cost of tree updates
        // at a linear rebuild instead of doing up to C logarithmic updates.
        std::size_t changes = 0;
        for(const auto& entry : incident[variable]){
            std::size_t& count = true_count[entry.clause];
            const bool before = count != 0;
            count = entry.after_flip(count, value);
            if(before == (count != 0)) continue;
            if(++changes > update_limit) continue;
            if(before) --score;
            else ++score;
            for(std::size_t i = entry.clause + 1; i < unsatisfied.size(); i += i & -i){
                if(before) ++unsatisfied[i];
                else --unsatisfied[i];
            }
        }
        if(changes > update_limit) score = rebuild();
    }
};

template<class UniformRandomBitGenerator, class ChooseVariable>
[[nodiscard]] SatSearchResult focused_sat_search(
    const CnfFormula& formula,
    UniformRandomBitGenerator& generator,
    std::size_t steps_per_restart,
    std::size_t restart_limit,
    ChooseVariable choose_variable
){
    SatSearchResult result = initial_sat_result(formula);
    if(result.found || has_empty_clause(formula)) return result;
    // Check the total flip budget without multiplying two size_t limits.
    constexpr std::size_t minimum_budget = 32;
    const bool use_index = restart_limit != 0 && steps_per_restart > (minimum_budget - 1) / restart_limit;
    std::optional<SatFlipIndex> index;
    for(std::size_t restart = 0; restart < restart_limit; ++restart){
        checked_increment(result.restarts, "SAT restart counter overflow");
        BooleanAssignment assignment = random_boolean_assignment(formula.variable_count(), generator);
        std::size_t score = index ? index->reset(assignment) : formula.satisfied_clause_count(assignment);
        consider_assignment(formula, assignment, score, result);
        if(result.found) return result;

        for(std::size_t step = 0; step < steps_per_restart; ++step){
            // Avoid building incidence lists for searches that finish almost immediately.
            if(use_index && result.steps == 4){
                index.emplace(formula);
                score = index->reset(assignment);
            }
            std::uniform_int_distribution<std::size_t> choose_clause(0, formula.clause_count() - score - 1);
            const std::size_t rank = choose_clause(generator);
            const std::size_t clause = index ? index->select(rank)
                : formula.unsatisfied_clause_indices(assignment)[rank];
            const auto variables = clause_variables(formula.clauses()[clause]);
            const auto breaks = [&](std::size_t v){
                return index ? index->breaks(v, assignment[v] != 0)
                             : break_count_after_flip(formula, assignment, v);
            };
            const std::size_t chosen = choose_variable(variables, breaks);
            if(index) index->flip(chosen, assignment[chosen] != 0, score);
            assignment[chosen] ^= static_cast<unsigned char>(1);
            if(!index) score = formula.satisfied_clause_count(assignment);
            checked_increment(result.steps, "SAT step counter overflow");
            consider_assignment(formula, assignment, score, result);
            if(result.found) return result;
        }
    }
    return result;
}

}  // namespace detail

template<class UniformRandomBitGenerator>
[[nodiscard]] SatSearchResult gsat(
    const CnfFormula& formula,
    UniformRandomBitGenerator& generator,
    std::size_t steps_per_restart,
    std::size_t restart_limit
){
    SatSearchResult result = detail::initial_sat_result(formula);
    if(result.found || detail::has_empty_clause(formula)) return result;
    const auto occurrences = detail::clause_occurrences(formula);
    std::vector<long long> gain(formula.variable_count());

    for(std::size_t restart = 0; restart < restart_limit; ++restart){
        detail::checked_increment(result.restarts, "SAT restart counter overflow");
        BooleanAssignment assignment = detail::random_boolean_assignment(
            formula.variable_count(), generator
        );
        std::size_t score = formula.satisfied_clause_count(assignment);
        detail::consider_assignment(formula, assignment, score, result);
        if(result.found) return result;

        for(std::size_t step = 0; step < steps_per_restart; ++step){
            detail::flip_gains(occurrences, assignment, gain);
            std::size_t best_variable = 0;
            long long best_gain = gain[0];
            for(std::size_t variable = 1; variable < formula.variable_count(); ++variable){
                if(gain[variable] > best_gain){
                    best_gain = gain[variable];
                    best_variable = variable;
                }
            }
            const std::size_t best_score = static_cast<std::size_t>(
                static_cast<long long>(score) + best_gain
            );
            assignment[best_variable] ^= static_cast<unsigned char>(1);
            score = best_score;
            detail::checked_increment(result.steps, "SAT step counter overflow");
            detail::consider_assignment(formula, assignment, score, result);
            if(result.found) return result;
        }
    }
    return result;
}

template<class UniformRandomBitGenerator>
[[nodiscard]] SatSearchResult walksat(
    const CnfFormula& formula,
    UniformRandomBitGenerator& generator,
    std::size_t steps_per_restart,
    std::size_t restart_limit,
    double random_walk_probability = 0.5
){
    if(!std::isfinite(random_walk_probability)
       || random_walk_probability < 0.0
       || random_walk_probability > 1.0){
        throw std::invalid_argument("WalkSAT random-walk probability must be in [0, 1]");
    }
    std::bernoulli_distribution use_random_walk(random_walk_probability);
    return detail::focused_sat_search(
        formula, generator, steps_per_restart, restart_limit,
        [&](const auto& variables, const auto& breaks){
            if(use_random_walk(generator)){
                std::uniform_int_distribution<std::size_t> choose_variable(0, variables.size() - 1);
                return variables[choose_variable(generator)];
            }
            std::size_t chosen = variables.front();
            std::size_t best_break = breaks(chosen);
            for(std::size_t i = 1; i < variables.size(); ++i){
                const std::size_t candidate = breaks(variables[i]);
                if(candidate < best_break){
                    best_break = candidate;
                    chosen = variables[i];
                }
            }
            return chosen;
        }
    );
}

template<class UniformRandomBitGenerator>
[[nodiscard]] SatSearchResult probsat(
    const CnfFormula& formula,
    UniformRandomBitGenerator& generator,
    std::size_t steps_per_restart,
    std::size_t restart_limit,
    double break_penalty_base = 2.3
){
    if(!std::isfinite(break_penalty_base) || break_penalty_base <= 1.0){
        throw std::invalid_argument("ProbSAT break-penalty base must be finite and greater than one");
    }
    return detail::focused_sat_search(
        formula, generator, steps_per_restart, restart_limit,
        [&](const auto& variables, const auto& break_count){
            std::vector<std::size_t> breaks;
            breaks.reserve(variables.size());
            for(const std::size_t variable : variables){
                breaks.push_back(break_count(variable));
            }
            const std::size_t minimum = *std::min_element(breaks.begin(), breaks.end());
            std::vector<double> weights;
            weights.reserve(breaks.size());
            for(const std::size_t value : breaks){
                weights.push_back(std::pow(
                    break_penalty_base,
                    -static_cast<double>(value - minimum)
                ));
            }
            std::discrete_distribution<std::size_t> choose_variable(
                weights.begin(), weights.end()
            );
            return variables[choose_variable(generator)];
        }
    );
}

}  // namespace approximate::constraint

#endif  // CPPLIB_SRC_APPROXIMATE_CONSTRAINT_SAT_LOCAL_SEARCH_HPP_INCLUDED
