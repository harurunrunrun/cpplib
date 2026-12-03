#ifndef CPPLIB_SRC_ALGORITHM_STRING_SUFFIX_SUFFIX_AUTOMATON_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_STRING_SUFFIX_SUFFIX_AUTOMATON_HPP_INCLUDED

#include "../../../structure/array/static_or_vector.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <limits>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

template<int ALPHABET, int MAX_STATES = -1, char OFFSET = 'a'>
struct SuffixAutomaton{
    static_assert(ALPHABET > 0);
    static_assert(MAX_STATES == -1 || MAX_STATES > 0);

    struct State{
        std::array<int, ALPHABET> next;
        int link = -1;
        int length = 0;
        long long occurrence = 0;

        State(){
            next.fill(-1);
        }
    };

    struct Match{
        int position;
        int length;
    };

private:
    int used = 1;
    int last_state = 0;
    bool occurrence_built = false;
    static constexpr int state_capacity = MAX_STATES < 0 ? std::numeric_limits<int>::max() : MAX_STATES;
    cpplib_detail::StaticOrVector<State, (MAX_STATES < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_STATES))> states{};

    int char_id(char c) const{
        int id = static_cast<int>(c - OFFSET);
        if(id < 0 || ALPHABET <= id)[[unlikely]]{
            throw std::runtime_error("library assertion fault: character is out of alphabet.");
        }
        return id;
    }
public:
    SuffixAutomaton(){ states.resize(1); }

    explicit SuffixAutomaton(std::string_view s): SuffixAutomaton(){
        if constexpr(MAX_STATES < 0){
            if(s.size() <= static_cast<std::size_t>(state_capacity) / 2){
                states.reserve(2 * s.size());
            }
        }
        for(char c: s) extend(c);
    }

    int size() const{ return used; }
    int last() const{ return last_state; }
    const State& operator[](int state) const{
        if(state < 0 || used <= state)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (operator[]).");
        }
        return states[state];
    }

    int extend(char c){
        const int x = char_id(c);
        const int room = state_capacity - used;
        if(room < 2)[[unlikely]]{
            if(room == 0){
                throw std::runtime_error("library assertion fault: capacity exceeded (extend).");
            }
            // The final available slot suffices if this extension needs no clone.
            int p = last_state;
            while(p != -1 && states[p].next[x] == -1) p = states[p].link;
            if(p != -1 && states[p].length + 1 != states[states[p].next[x]].length){
                throw std::runtime_error("library assertion fault: capacity exceeded (extend).");
            }
        }
        // Reserve the states needed by this extension before changing any transitions.
        const std::size_t needed = static_cast<std::size_t>(used) + std::min(room, 2);
        states.ensure(needed);
        occurrence_built = false;
        const int cur = used++;
        states[cur].length = states[last_state].length + 1;
        states[cur].occurrence = 1;

        int p = last_state;
        while(p != -1 && states[p].next[x] == -1){
            states[p].next[x] = cur;
            p = states[p].link;
        }
        if(p == -1){
            states[cur].link = 0;
        }else{
            int q = states[p].next[x];
            if(states[p].length + 1 == states[q].length){
                states[cur].link = q;
            }else{
                const int clone = used++;
                states[clone] = states[q];
                states[clone].length = states[p].length + 1;
                states[clone].occurrence = 0;
                while(p != -1 && states[p].next[x] == q){
                    states[p].next[x] = clone;
                    p = states[p].link;
                }
                states[q].link = states[cur].link = clone;
            }
        }
        last_state = cur;
        return cur;
    }

    bool contains(std::string_view s) const{
        int v = 0;
        for(char c: s){
            int id = char_id(c);
            v = states[v].next[id];
            if(v == -1) return false;
        }
        return true;
    }

    long long count_distinct_substrings() const{
        long long result = 0;
        for(int v = 1; v < used; v++){
            result += states[v].length - states[states[v].link].length;
        }
        return result;
    }

    void build_occurrences(){
        if(occurrence_built) return;
        const int max_len = states[last_state].length;
        std::vector<int> count(static_cast<std::size_t>(max_len) + 1), order(static_cast<std::size_t>(used));
        int prefix_length = 1;
        for(int v = 0; v < used; v++){
            const int length = states[v].length;
            // Each prefix state precedes its clone, whose length is strictly smaller.
            const bool is_prefix = length == prefix_length;
            states[v].occurrence = is_prefix;
            prefix_length += is_prefix;
            ++count[length];
        }
        for(int i = 1; i <= max_len; i++) count[static_cast<std::size_t>(i)] += count[static_cast<std::size_t>(i - 1)];
        for(int v = used - 1; v >= 0; v--){
            order[static_cast<std::size_t>(--count[static_cast<std::size_t>(states[v].length)])] = v;
        }
        for(int i = used - 1; i > 0; i--){
            int v = order[static_cast<std::size_t>(i)];
            if(states[v].link != -1) states[states[v].link].occurrence += states[v].occurrence;
        }
        occurrence_built = true;
    }

    long long occurrence_count(std::string_view s){
        build_occurrences();
        int v = 0;
        for(char c: s){
            int id = char_id(c);
            v = states[v].next[id];
            if(v == -1) return 0;
        }
        return states[v].occurrence;
    }

    std::vector<long long> maximum_occurrences_by_length(){
        build_occurrences();
        const int text_length = states[last_state].length;
        std::vector<long long> result(static_cast<std::size_t>(text_length));
        for(int v = 1; v < used; v++){
            const int length = states[v].length;
            result[static_cast<std::size_t>(length - 1)] = std::max(
                result[static_cast<std::size_t>(length - 1)],
                states[v].occurrence
            );
        }
        for(int length = text_length - 1; length > 0; length--){
            result[static_cast<std::size_t>(length - 1)] = std::max(
                result[static_cast<std::size_t>(length - 1)],
                result[static_cast<std::size_t>(length)]
            );
        }
        return result;
    }

    Match longest_common_substring(std::string_view s) const{
        int v = 0;
        int len = 0;
        Match best{0, 0};
        for(int i = 0; i < static_cast<int>(s.size()); i++){
            int id = char_id(s[static_cast<std::size_t>(i)]);
            while(v != 0 && states[v].next[id] == -1){
                v = states[v].link;
                len = states[v].length;
            }
            if(states[v].next[id] != -1){
                v = states[v].next[id];
                len++;
            }else{
                v = 0;
                len = 0;
            }
            if(best.length < len){
                best.length = len;
                best.position = i - len + 1;
            }
        }
        return best;
    }

    int longest_common_substring_length(
        std::span<const std::string_view> additional_strings
    ) const{
        const int text_length = states[last_state].length;
        std::vector<int> count(text_length + 1), order(used);
        for(int v = 0; v < used; v++) count[states[v].length]++;
        for(int length = 1; length <= text_length; length++){
            count[length] += count[length - 1];
        }
        for(int v = used - 1; v >= 0; v--){
            order[--count[states[v].length]] = v;
        }

        std::vector<int> common(used);
        for(int v = 0; v < used; v++) common[v] = states[v].length;

        for(std::string_view text: additional_strings){
            std::vector<int> best(used);
            int state = 0;
            int matched = 0;
            for(char c: text){
                const int id = char_id(c);
                while(state != 0 && states[state].next[id] == -1){
                    state = states[state].link;
                    matched = std::min(matched, states[state].length);
                }
                if(states[state].next[id] == -1){
                    state = 0;
                    matched = 0;
                }else{
                    state = states[state].next[id];
                    matched++;
                    best[state] = std::max(best[state], matched);
                }
            }

            for(int index = used - 1; index > 0; index--){
                const int v = order[index];
                const int parent = states[v].link;
                best[parent] = std::max(
                    best[parent],
                    std::min(best[v], states[parent].length)
                );
            }
            for(int v = 0; v < used; v++){
                common[v] = std::min(common[v], best[v]);
            }
        }

        return *std::max_element(common.begin(), common.end());
    }
};

namespace suffix_automaton_internal{

inline constexpr std::size_t byte_suffix_automaton_max_text_size =
    static_cast<std::size_t>(std::numeric_limits<int>::max() / 2) + 1;

inline std::size_t checked_byte_suffix_automaton_state_capacity(
    std::size_t text_size
){
    if(text_size > byte_suffix_automaton_max_text_size)[[unlikely]]{
        throw std::length_error(
            "library assertion fault: text is too long for int state "
            "identifiers (ByteSuffixAutomaton)."
        );
    }
    if(text_size == 0){
        return 1;
    }
    if(text_size == 1){
        return 2;
    }
    return 2 * text_size - 1;
}

class ByteSuffixAutomaton{
public:
    struct State{
        std::vector<std::pair<unsigned char, int>> next;
        int link = -1;
        int length = 0;
        int first_end = -1;
    };

private:
    std::vector<State> states_{{}};
    int last_ = 0;

    int append_state(State state){
        if(states_.size() >=
           static_cast<std::size_t>(std::numeric_limits<int>::max()))[[unlikely]]{
            throw std::length_error(
                "library assertion fault: state capacity exceeded "
                "(ByteSuffixAutomaton)."
            );
        }
        const int state_id = static_cast<int>(states_.size());
        states_.push_back(std::move(state));
        return state_id;
    }

    int transition(int state, unsigned char byte) const{
        for(const auto& [label, target]:
            states_[static_cast<std::size_t>(state)].next){
            if(label == byte) return target;
        }
        return -1;
    }

    void set_transition(int state, unsigned char byte, int target){
        auto& transitions = states_[static_cast<std::size_t>(state)].next;
        for(auto& [label, destination]: transitions){
            if(label == byte){
                destination = target;
                return;
            }
        }
        transitions.push_back({byte, target});
    }

public:
    ByteSuffixAutomaton() = default;

    explicit ByteSuffixAutomaton(std::string_view text){
        states_.reserve(
            checked_byte_suffix_automaton_state_capacity(text.size())
        );
        int position = 0;
        for(const unsigned char byte: text) extend(byte, position++);
    }

    void extend(unsigned char byte, int position){
        const int current = append_state(State{});
        states_[static_cast<std::size_t>(current)].length =
            states_[static_cast<std::size_t>(last_)].length + 1;
        states_[static_cast<std::size_t>(current)].first_end = position;

        int suffix = last_;
        while(suffix != -1 && transition(suffix, byte) == -1){
            set_transition(suffix, byte, current);
            suffix = states_[static_cast<std::size_t>(suffix)].link;
        }
        if(suffix == -1){
            states_[static_cast<std::size_t>(current)].link = 0;
        }else{
            const int target = transition(suffix, byte);
            if(states_[static_cast<std::size_t>(suffix)].length + 1 ==
               states_[static_cast<std::size_t>(target)].length){
                states_[static_cast<std::size_t>(current)].link = target;
            }else{
                const int clone = append_state(
                    states_[static_cast<std::size_t>(target)]
                );
                states_[static_cast<std::size_t>(clone)].length =
                    states_[static_cast<std::size_t>(suffix)].length + 1;
                while(suffix != -1 && transition(suffix, byte) == target){
                    set_transition(suffix, byte, clone);
                    suffix = states_[static_cast<std::size_t>(suffix)].link;
                }
                states_[static_cast<std::size_t>(target)].link = clone;
                states_[static_cast<std::size_t>(current)].link = clone;
            }
        }
        last_ = current;
    }

    int next(int state, unsigned char byte) const{
        return transition(state, byte);
    }

    const State& operator[](int state) const{
        return states_[static_cast<std::size_t>(state)];
    }

    int size() const{
        return static_cast<int>(states_.size());
    }

    std::vector<int> length_order() const{
        const int maximum = states_[static_cast<std::size_t>(last_)].length;
        std::vector<int> count(static_cast<std::size_t>(maximum + 1));
        std::vector<int> order(states_.size());
        for(const State& state: states_){
            ++count[static_cast<std::size_t>(state.length)];
        }
        for(int length = 1; length <= maximum; ++length){
            count[static_cast<std::size_t>(length)] +=
                count[static_cast<std::size_t>(length - 1)];
        }
        for(int state = size() - 1; state >= 0; --state){
            order[static_cast<std::size_t>(
                --count[static_cast<std::size_t>(
                    states_[static_cast<std::size_t>(state)].length
                )]
            )] = state;
        }
        return order;
    }
};

} // namespace suffix_automaton_internal

#endif  // CPPLIB_SRC_ALGORITHM_STRING_SUFFIX_SUFFIX_AUTOMATON_HPP_INCLUDED
