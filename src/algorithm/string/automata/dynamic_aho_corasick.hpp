#ifndef CPPLIB_SRC_ALGORITHM_STRING_AUTOMATA_DYNAMIC_AHO_CORASICK_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_STRING_AUTOMATA_DYNAMIC_AHO_CORASICK_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <cstddef>
#include <iterator>
#include <limits>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

class DynamicAhoCorasick{
    struct StaticAutomaton{
        struct Node{
            int offset = -1;
            int failure = 0;
            long long output = 0;
        };
        struct Transition{
            int to;
            unsigned char symbol;
        };
        struct Link{
            Transition transition;
            int next;
        };

        std::vector<Node> nodes;
        std::vector<Transition> transitions;
        std::array<int, 256> root{};

        std::span<const Transition> outgoing(int node) const{
            const auto first = static_cast<std::size_t>(nodes[node].offset);
            const auto last = static_cast<std::size_t>(nodes[node + 1].offset);
            return std::span<const Transition>(transitions).subspan(first, last - first);
        }

        int lookup(int node, unsigned char symbol) const{
            if(node == 0) return root[symbol];
            const auto row = outgoing(node);
            if(row.size() <= 8){
                for(const auto& edge: row) if(edge.symbol == symbol) return edge.to;
                return 0;
            }
            const auto found = std::lower_bound(row.begin(), row.end(), symbol,
                [](const Transition& edge, unsigned char key){ return edge.symbol < key; });
            return found != row.end() && found->symbol == symbol ? found->to : 0;
        }

        int advance(int node, unsigned char symbol) const{
            while(true){
                const int to = lookup(node, symbol);
                if(to != 0 || node == 0) return to;
                node = nodes[node].failure;
            }
        }

        StaticAutomaton() = default;

        explicit StaticAutomaton(const std::vector<std::string_view>& patterns): nodes(1){
            {
                std::vector<Link> links;
                for(std::string_view pattern: patterns){
                    int node = 0;
                    for(unsigned char symbol: pattern){
                        int child = node == 0 ? root[symbol] : 0;
                        if(node != 0){
                            for(int i = nodes[node].offset; i != -1; i = links[i].next){
                                if(links[i].transition.symbol == symbol){
                                    child = links[i].transition.to;
                                    break;
                                }
                            }
                        }
                        if(child == 0){
                            if(nodes.size() == static_cast<std::size_t>(std::numeric_limits<int>::max())){
                                throw std::length_error("DynamicAhoCorasick node capacity exceeded");
                            }
                            child = static_cast<int>(nodes.size());
                            links.push_back({{child, symbol}, nodes[node].offset});
                            nodes[node].offset = static_cast<int>(links.size() - 1);
                            if(node == 0) root[symbol] = child;
                            nodes.emplace_back();
                        }
                        node = child;
                    }
                    ++nodes[node].output;
                }

                transitions.reserve(links.size());
                for(auto& node: nodes){
                    int link = node.offset;
                    node.offset = static_cast<int>(transitions.size());
                    for(int i = link; i != -1; i = links[i].next) transitions.push_back(links[i].transition);
                    if(transitions.size() - node.offset > 8){
                        std::sort(transitions.begin() + node.offset, transitions.end(),
                            [](const Transition& a, const Transition& b){ return a.symbol < b.symbol; });
                    }
                }
                nodes.emplace_back();
                nodes.back().offset = static_cast<int>(transitions.size());
            }

            std::vector<int> order;
            order.reserve(nodes.size() - 2);
            for(const auto& edge: outgoing(0)) order.push_back(edge.to);
            for(std::size_t i = 0; i < order.size(); ++i){
                const int node = order[i];
                const int failure = nodes[node].failure;
                nodes[node].output += nodes[failure].output;
                for(const auto& edge: outgoing(node)){
                    nodes[edge.to].failure = advance(failure, edge.symbol);
                    order.push_back(edge.to);
                }
            }
        }

        long long count_matches(std::string_view text) const{
            if(nodes.empty()) return 0;
            long long result = nodes[0].output;
            int state = 0;
            for(unsigned char symbol: text){
                state = advance(state, symbol);
                result += nodes[state].output;
            }
            return result;
        }
    };

    struct Bucket{
        std::vector<std::string> patterns;
        StaticAutomaton automaton;
    };

    std::vector<Bucket> positive_;
    std::vector<Bucket> negative_;
    std::unordered_map<std::string, int> multiplicity_;

    static void insert_bucket(
        std::vector<Bucket>& buckets,
        std::string pattern
    ){
        std::size_t size = 1;
        std::size_t level = 0;
        while(level < buckets.size() && !buckets[level].patterns.empty()){
            size += buckets[level].patterns.size();
            ++level;
        }
        std::vector<std::string_view> patterns;
        patterns.reserve(size);
        patterns.emplace_back(pattern);
        for(std::size_t i = 0; i < level; ++i){
            for(const auto& previous: buckets[i].patterns) patterns.emplace_back(previous);
        }
        Bucket prepared;
        prepared.patterns.reserve(size);
        prepared.automaton = StaticAutomaton(patterns);
        if(level == buckets.size()) buckets.emplace_back();

        prepared.patterns.push_back(std::move(pattern));
        for(std::size_t i = 0; i < level; ++i){
            auto& previous = buckets[i].patterns;
            std::move(previous.begin(), previous.end(), std::back_inserter(prepared.patterns));
            buckets[i] = Bucket{};
        }
        buckets[level] = std::move(prepared);
    }

    static long long count_buckets(
        const std::vector<Bucket>& buckets,
        std::string_view text
    ){
        long long result = 0;
        for(const Bucket& bucket: buckets){
            if(!bucket.patterns.empty()){
                result += bucket.automaton.count_matches(text);
            }
        }
        return result;
    }

public:
    void insert(std::string pattern){
        const auto [entry, added] = multiplicity_.try_emplace(pattern, 0);
        try{
            insert_bucket(positive_, std::move(pattern));
        }catch(...){
            if(added) multiplicity_.erase(entry);
            throw;
        }
        ++entry->second;
    }

    void erase(const std::string& pattern){
        const auto iterator = multiplicity_.find(pattern);
        if(iterator == multiplicity_.end() || iterator->second == 0)
            [[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: missing pattern "
                "(DynamicAhoCorasick::erase)."
            );
        }
        insert_bucket(negative_, pattern);
        if(--iterator->second == 0) multiplicity_.erase(iterator);
    }

    int pattern_count(const std::string& pattern) const{
        const auto iterator = multiplicity_.find(pattern);
        return iterator == multiplicity_.end() ? 0 : iterator->second;
    }

    long long count_matches(std::string_view text) const{
        return count_buckets(positive_, text)
            - count_buckets(negative_, text);
    }
};

#endif  // CPPLIB_SRC_ALGORITHM_STRING_AUTOMATA_DYNAMIC_AHO_CORASICK_HPP_INCLUDED
