#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_CONSTRAINTS_LOGICAL_HORN_SAT_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_CONSTRAINTS_LOGICAL_HORN_SAT_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <vector>

struct HornClause{
    // Represents (not x_1) or ... or (not x_k) or positive_variable.
    // positive_variable == -1 means that the positive literal is absent.
    std::vector<int> negative_variables;
    int positive_variable = -1;
};

struct HornSatResult{
    bool satisfiable = false;
    std::vector<char> minimum_model;
};

inline HornSatResult horn_sat(
    int variable_count,
    const std::vector<HornClause>& clauses
){
    if(variable_count < 0)[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: range violation (horn_sat)."
        );
    }

    std::vector<std::size_t> offset(
        static_cast<std::size_t>(variable_count) + 1
    );
    std::vector<std::size_t> remaining(clauses.size());
    for(std::size_t clause_index = 0;
        clause_index < clauses.size();
        ++clause_index
    ){
        const HornClause& clause = clauses[clause_index];
        if(clause.positive_variable < -1
            || variable_count <= clause.positive_variable)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: range violation (horn_sat)."
            );
        }
        remaining[clause_index] = clause.negative_variables.size();
        for(int variable: clause.negative_variables){
            if(variable < 0 || variable_count <= variable)[[unlikely]]{
                throw std::runtime_error(
                    "library assertion fault: range violation (horn_sat)."
                );
            }
            ++offset[static_cast<std::size_t>(variable) + 1];
        }
    }
    std::partial_sum(offset.begin(), offset.end(), offset.begin());
    std::vector<std::size_t> containing(offset.back());
    for(std::size_t clause_index = 0;
        clause_index < clauses.size(); ++clause_index){
        for(int variable: clauses[clause_index].negative_variables){
            containing[offset[static_cast<std::size_t>(variable)]++] =
                clause_index;
        }
    }
    std::move_backward(offset.begin(), offset.end() - 1, offset.end());
    offset.front() = 0;

    std::vector<char> model(static_cast<std::size_t>(variable_count), 0);
    std::vector<int> queue;
    queue.reserve(static_cast<std::size_t>(variable_count));
    const auto force = [&](int variable) -> void {
        char& value = model[static_cast<std::size_t>(variable)];
        if(value == 0){
            value = 1;
            queue.push_back(variable);
        }
    };

    for(std::size_t clause_index = 0;
        clause_index < clauses.size();
        ++clause_index
    ){
        if(remaining[clause_index] != 0) continue;
        const int positive = clauses[clause_index].positive_variable;
        if(positive == -1) return {false, {}};
        force(positive);
    }

    for(std::size_t head = 0; head < queue.size(); ++head){
        const int variable = queue[head];
        for(std::size_t occurrence = offset[static_cast<std::size_t>(variable)];
            occurrence < offset[static_cast<std::size_t>(variable) + 1];
            ++occurrence){
            const std::size_t clause_index = containing[occurrence];
            std::size_t& count = remaining[clause_index];
            --count;
            if(count != 0) continue;
            const int positive = clauses[clause_index].positive_variable;
            if(positive == -1) return {false, {}};
            force(positive);
        }
    }
    return {true, std::move(model)};
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_CONSTRAINTS_LOGICAL_HORN_SAT_HPP_INCLUDED
