#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_RESILIENCE_DOMINATOR_TREE_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_RESILIENCE_DOMINATOR_TREE_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <vector>

struct DominatorTreeResult{
    std::vector<int> immediate_dominator;
    std::vector<std::vector<int>> tree;
    std::vector<int> dfs_order;
};

inline DominatorTreeResult dominator_tree(
    const std::vector<std::vector<int>>& graph,
    int source
){
    const int n = static_cast<int>(graph.size());
    if(source < 0 || n <= source)[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: range violation (dominator_tree source)."
        );
    }
    for(const auto& edges: graph){
        for(int to: edges){
            if(to < 0 || n <= to)[[unlikely]]{
                throw std::runtime_error(
                    "library assertion fault: range violation (dominator_tree edge)."
                );
            }
        }
    }

    std::vector<int> dfs_index(static_cast<std::size_t>(n), -1);
    std::vector<int> order;
    order.reserve(static_cast<std::size_t>(n));
    std::vector<int> parent = {-1};
    parent.reserve(static_cast<std::size_t>(n));
    dfs_index[static_cast<std::size_t>(source)] = 0;
    order.push_back(source);
    {
        struct Frame{
            int vertex;
            std::size_t next_edge;
        };
        std::vector<Frame> stack = {{source, 0}};
        stack.reserve(static_cast<std::size_t>(n));
        while(!stack.empty()){
            auto& frame = stack.back();
            const auto& row = graph[frame.vertex];
            std::size_t edge = frame.next_edge;
            while(edge < row.size() && dfs_index[row[edge]] != -1) ++edge;
            if(edge == row.size()){
                stack.pop_back();
                continue;
            }
            const int to = row[edge];
            frame.next_edge = edge + 1;
            dfs_index[to] = static_cast<int>(order.size());
            parent.push_back(dfs_index[frame.vertex]);
            order.push_back(to);
            stack.push_back({to, 0});
        }
    }

    const int reachable = static_cast<int>(order.size());
    const auto make_result = [&](const std::vector<int>& immediate){
        DominatorTreeResult result;
        result.immediate_dominator.assign(n, -1);
        result.tree.resize(n);
        for(int index = 0; index < reachable; ++index){
            const int vertex = order[index];
            const int dominator = order[immediate[index]];
            result.immediate_dominator[vertex] = dominator;
            if(vertex != source) result.tree[dominator].push_back(vertex);
        }
        result.dfs_order = std::move(order);
        return result;
    };
    std::vector<int> semi(static_cast<std::size_t>(reachable));
    std::iota(semi.begin(), semi.end(), 0);
    std::vector<std::size_t> offset(static_cast<std::size_t>(reachable) + 1);
    for(int from = 0; from < reachable; ++from){
        for(int to: graph[order[from]]){
            const int target = dfs_index[to];
            // Earlier predecessors have not been linked when the target is processed.
            if(from < target) semi[target] = std::min(semi[target], from);
            else if(target != 0 && from > target) ++offset[static_cast<std::size_t>(target) + 1];
        }
    }
    std::partial_sum(offset.begin(), offset.end(), offset.begin());
    if(offset.back() == 0 && std::equal(semi.begin() + 1, semi.end(), parent.begin() + 1)){
        // Every bucket resolves to its DFS parent before that parent is linked.
        parent[0] = 0;
        return make_result(parent);
    }
    std::vector<int> predecessor(offset.back());
    if(!predecessor.empty()){
        for(int from = 0; from < reachable; ++from){
            for(int to: graph[order[from]]){
                const int target = dfs_index[to];
                if(target != 0 && from > target) predecessor[offset[target]++] = from;
            }
        }
        std::move_backward(offset.begin(), offset.end() - 1, offset.end());
        offset.front() = 0;
    }

    struct Link{
        int ancestor = -1;
        int label = -1;
        int minimum = -1;
    };
    std::vector<Link> link(static_cast<std::size_t>(reachable));
    std::vector<int> immediate(static_cast<std::size_t>(reachable), -1);
    std::vector<int> bucket(static_cast<std::size_t>(reachable), -1);
    std::vector<int> next_candidate(static_cast<std::size_t>(reachable));
    std::vector<int> path;
    path.reserve(static_cast<std::size_t>(reachable));
    const auto eval = [&](int vertex) -> const Link& {
        path.clear();
        int current = vertex;
        while(link[current].ancestor != -1){
            const int parent_vertex = link[current].ancestor;
            if(link[parent_vertex].ancestor == -1) break;
            path.push_back(current);
            current = parent_vertex;
        }
        for(auto iterator = path.rbegin(); iterator != path.rend(); ++iterator){
            auto& node = link[*iterator];
            const auto& parent_node = link[node.ancestor];
            if(parent_node.minimum < node.minimum){
                node.label = parent_node.label;
                node.minimum = parent_node.minimum;
            }
            node.ancestor = parent_node.ancestor;
        }
        return link[vertex];
    };

    for(int vertex = reachable - 1; vertex >= 1; --vertex){
        for(std::size_t i = offset[vertex]; i < offset[vertex + 1]; ++i){
            semi[vertex] = std::min(semi[vertex], eval(predecessor[i]).minimum);
        }
        int& head = bucket[semi[vertex]];
        next_candidate[vertex] = std::exchange(head, vertex);
        const int parent_vertex = parent[vertex];
        link[vertex] = {parent_vertex, vertex, semi[vertex]};
        for(int candidate = std::exchange(bucket[parent_vertex], -1); candidate != -1; candidate = next_candidate[candidate]){
            const auto& representative = eval(candidate);
            immediate[candidate] = representative.minimum < semi[candidate]
                ? representative.label : parent_vertex;
        }
    }

    immediate[0] = 0;
    for(int vertex = 1; vertex < reachable; ++vertex){
        if(immediate[static_cast<std::size_t>(vertex)] !=
           semi[static_cast<std::size_t>(vertex)]){
            immediate[static_cast<std::size_t>(vertex)] = immediate[static_cast<std::size_t>(
                immediate[static_cast<std::size_t>(vertex)]
            )];
        }
    }

    return make_result(immediate);
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_RESILIENCE_DOMINATOR_TREE_HPP_INCLUDED
