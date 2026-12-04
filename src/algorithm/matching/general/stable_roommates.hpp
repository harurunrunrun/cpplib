#ifndef CPPLIB_SRC_ALGORITHM_MATCHING_GENERAL_STABLE_ROOMMATES_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATCHING_GENERAL_STABLE_ROOMMATES_HPP_INCLUDED

#include <cstddef>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

inline std::optional<std::vector<int>> stable_roommates(
    const std::vector<std::vector<int>>& preferences
){
    const int count = static_cast<int>(preferences.size());
    if((count & 1) != 0) return std::nullopt;
    if(count == 0) return std::vector<int>{};
    const std::size_t matrix_size =
        static_cast<std::size_t>(count) * static_cast<std::size_t>(count);
    const auto index = [count](int person, int other){
        return static_cast<std::size_t>(person)
            * static_cast<std::size_t>(count)
            + static_cast<std::size_t>(other);
    };
    std::vector<int> rank(matrix_size, -1);
    for(int person = 0; person < count; ++person){
        const auto& row = preferences[static_cast<std::size_t>(person)];
        if(static_cast<int>(row.size()) != count - 1)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: incomplete preference list "
                "(stable_roommates)."
            );
        }
        for(int position = 0; position < count - 1; ++position){
            const int other = row[static_cast<std::size_t>(position)];
            if(other < 0 || count <= other || other == person
                || rank[index(person, other)] != -1)[[unlikely]]{
                throw std::runtime_error(
                    "library assertion fault: invalid preference list "
                    "(stable_roommates)."
                );
            }
            rank[index(person, other)] = position;
        }
    }

    constexpr int inactive = -2;
    std::vector<int> previous(matrix_size, inactive);
    std::vector<int> next(matrix_size, inactive);
    std::vector<int> head(static_cast<std::size_t>(count));
    std::vector<int> tail(static_cast<std::size_t>(count));
    std::vector<int> list_size(
        static_cast<std::size_t>(count), count - 1
    );
    for(int person = 0; person < count; ++person){
        const auto& row = preferences[static_cast<std::size_t>(person)];
        head[static_cast<std::size_t>(person)] = row.front();
        tail[static_cast<std::size_t>(person)] = row.back();
        for(int position = 0; position < count - 1; ++position){
            const int other = row[static_cast<std::size_t>(position)];
            previous[index(person, other)] = position == 0
                ? -1 : row[static_cast<std::size_t>(position - 1)];
            next[index(person, other)] = position + 1 == count - 1
                ? -1 : row[static_cast<std::size_t>(position + 1)];
        }
    }
    auto erase_pair = [&](int first, int second){
        if(next[index(first, second)] == inactive) return;
        const auto erase_one = [&](int person, int other){
            const std::size_t entry = index(person, other);
            const int before = previous[entry];
            const int after = next[entry];
            if(before == -1) head[static_cast<std::size_t>(person)] = after;
            else next[index(person, before)] = after;
            if(after == -1) tail[static_cast<std::size_t>(person)] = before;
            else previous[index(person, after)] = before;
            next[entry] = inactive;
            --list_size[static_cast<std::size_t>(person)];
        };
        erase_one(first, second);
        erase_one(second, first);
    };

    std::vector<int> holder(static_cast<std::size_t>(count), -1);
    std::vector<int> free;
    free.reserve(static_cast<std::size_t>(count));
    for(int person = 0; person < count; ++person) free.push_back(person);
    for(std::size_t free_head = 0; free_head < free.size(); ++free_head){
        const int proposer = free[free_head];
        while(true){
            if(list_size[static_cast<std::size_t>(proposer)] == 0){
                return std::nullopt;
            }
            const int recipient = head[static_cast<std::size_t>(proposer)];
            const int previous =
                holder[static_cast<std::size_t>(recipient)];
            if(previous == -1){
                holder[static_cast<std::size_t>(recipient)] = proposer;
                break;
            }
            if(rank[index(recipient, proposer)]
                < rank[index(recipient, previous)]){
                erase_pair(previous, recipient);
                holder[static_cast<std::size_t>(recipient)] = proposer;
                free.push_back(previous);
                break;
            }
            erase_pair(proposer, recipient);
        }
    }
    for(int recipient = 0; recipient < count; ++recipient){
        const int proposal = holder[static_cast<std::size_t>(recipient)];
        int rejected = next[index(recipient, proposal)];
        while(rejected != -1){
            const int following = next[index(recipient, rejected)];
            erase_pair(recipient, rejected);
            rejected = following;
        }
    }

    while(true){
        int start_person = -1;
        for(int person = 0; person < count; ++person){
            if(list_size[static_cast<std::size_t>(person)] == 0){
                return std::nullopt;
            }
            if(list_size[static_cast<std::size_t>(person)] > 1){
                start_person = person;
                break;
            }
        }
        if(start_person == -1) break;
        std::vector<int> position(static_cast<std::size_t>(count), -1);
        std::vector<int> people;
        std::vector<int> second_choices;
        int person = start_person;
        while(position[static_cast<std::size_t>(person)] == -1){
            position[static_cast<std::size_t>(person)] =
                static_cast<int>(people.size());
            people.push_back(person);
            if(list_size[static_cast<std::size_t>(person)] < 2){
                return std::nullopt;
            }
            const int second = next[index(
                person, head[static_cast<std::size_t>(person)]
            )];
            second_choices.push_back(second);
            if(list_size[static_cast<std::size_t>(second)] == 0){
                return std::nullopt;
            }
            person = tail[static_cast<std::size_t>(second)];
        }
        const int cycle_start =
            position[static_cast<std::size_t>(person)];
        const int cycle_end = static_cast<int>(people.size());
        std::vector<std::pair<int, int>> deletions;
        for(int cycle_index = cycle_start;
            cycle_index < cycle_end; ++cycle_index){
            const int proposer = people[
                static_cast<std::size_t>(cycle_index)
            ];
            const int recipient =
                second_choices[static_cast<std::size_t>(cycle_index)];
            int other = next[index(recipient, proposer)];
            while(other != -1){
                const int following = next[index(recipient, other)];
                deletions.emplace_back(recipient, other);
                other = following;
            }
        }
        for(auto [first, second]: deletions){
            erase_pair(first, second);
        }
    }

    std::vector<int> match(static_cast<std::size_t>(count), -1);
    for(int person = 0; person < count; ++person){
        if(list_size[static_cast<std::size_t>(person)] != 1){
            return std::nullopt;
        }
        match[static_cast<std::size_t>(person)] =
            head[static_cast<std::size_t>(person)];
    }
    for(int person = 0; person < count; ++person){
        const int other = match[static_cast<std::size_t>(person)];
        if(other < 0 || count <= other
            || match[static_cast<std::size_t>(other)] != person){
            return std::nullopt;
        }
    }
    return match;
}

#endif  // CPPLIB_SRC_ALGORITHM_MATCHING_GENERAL_STABLE_ROOMMATES_HPP_INCLUDED
