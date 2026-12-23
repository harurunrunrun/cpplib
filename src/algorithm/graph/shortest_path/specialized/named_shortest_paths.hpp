#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_SPECIALIZED_NAMED_SHORTEST_PATHS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_SPECIALIZED_NAMED_SHORTEST_PATHS_HPP_INCLUDED

#include <optional>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "../source/dijkstra_distances.hpp"

template<class T>
class NamedShortestPaths{
    DijkstraGraph<T> graph_;
    std::unordered_map<std::string, int> index_;
    mutable std::vector<std::optional<DijkstraDistanceResult<T>>> cache_;

    int vertex_index(const std::string& name) const{
        const auto iterator = index_.find(name);
        if(iterator == index_.end())[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: unknown name (NamedShortestPaths)."
            );
        }
        return iterator->second;
    }

public:
    NamedShortestPaths(
        std::vector<std::string> names,
        std::vector<std::vector<DijkstraEdge<T>>> graph
    ): graph_(graph){
        const int n = static_cast<int>(names.size());
        if(graph_.size() != n)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: size mismatch (NamedShortestPaths)."
            );
        }
        index_.reserve(names.size() * 2);
        for(int vertex = 0; vertex < n; ++vertex){
            if(!index_.emplace(std::move(names[static_cast<std::size_t>(vertex)]), vertex).second){
                throw std::runtime_error(
                    "library assertion fault: duplicate name (NamedShortestPaths)."
                );
            }
        }
        cache_.resize(names.size());
    }

    int size() const{
        return graph_.size();
    }

    bool contains(const std::string& name) const{
        return index_.contains(name);
    }

    std::optional<T> distance(
        const std::string& source_name,
        const std::string& target_name
    ) const{
        const int source = vertex_index(source_name);
        const int target = vertex_index(target_name);
        auto& result = cache_[static_cast<std::size_t>(source)];
        if(!result) result = graph_.distances(source);
        if(!result->reachable[static_cast<std::size_t>(target)]) return std::nullopt;
        return result->dist[static_cast<std::size_t>(target)];
    }

    void clear_cache(){
        for(auto& result: cache_) result.reset();
    }
};

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_SPECIALIZED_NAMED_SHORTEST_PATHS_HPP_INCLUDED
