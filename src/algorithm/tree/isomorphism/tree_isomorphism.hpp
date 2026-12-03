#ifndef CPPLIB_SRC_ALGORITHM_TREE_ISOMORPHISM_TREE_ISOMORPHISM_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_TREE_ISOMORPHISM_TREE_ISOMORPHISM_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

namespace tree_isomorphism_detail{

struct TreeTraversal{
    std::vector<int> parent;
    std::vector<int> order;
};

inline TreeTraversal traverse_tree(
    const std::vector<std::vector<int>>& graph,
    int root,
    const char* message
){
    const std::size_t vertex_count = graph.size();
    if(vertex_count > static_cast<std::size_t>(std::numeric_limits<int>::max()) ||
       root < 0 || static_cast<std::size_t>(root) >= vertex_count)[[unlikely]]{
        throw std::runtime_error(message);
    }
    const int n = static_cast<int>(vertex_count);
    // Every non-parent arc must discover a new vertex. Requiring the reverse
    // parent arc exactly once ensures each edge is present in both directions.
    TreeTraversal traversal;
    traversal.parent.assign(vertex_count, -1);
    traversal.order.reserve(vertex_count);
    traversal.order.push_back(root);
    traversal.parent[root] = -2;
    for(std::size_t i = 0; i < traversal.order.size(); ++i){
        const int v = traversal.order[i];
        const int parent = traversal.parent[v];
        bool has_reverse_arc = (v == root);
        for(int to: graph[v]){
            if(to < 0 || to >= n)[[unlikely]]{
                throw std::runtime_error(message);
            }
            if(to == parent){
                if(has_reverse_arc)[[unlikely]] throw std::runtime_error(message);
                has_reverse_arc = true;
                continue;
            }
            if(traversal.parent[to] != -1)[[unlikely]]{
                throw std::runtime_error(message);
            }
            traversal.parent[to] = v;
            traversal.order.push_back(to);
        }
        if(!has_reverse_arc)[[unlikely]]{
            throw std::runtime_error(message);
        }
    }
    if(traversal.order.size() != vertex_count)[[unlikely]]{
        throw std::runtime_error(message);
    }
    traversal.parent[root] = -1;
    return traversal;
}

struct RootedTreeInfo{
    std::vector<int> parent;
    std::vector<int> height;
    int max_height = 0;
};

inline RootedTreeInfo build_rooted_tree(
    const std::vector<std::vector<int>>& graph,
    int root,
    const char* message
){
    auto traversal = traverse_tree(graph, root, message);
    RootedTreeInfo info;
    info.parent = std::move(traversal.parent);
    info.height.resize(graph.size());
    for(auto it = traversal.order.rbegin(); it != traversal.order.rend(); ++it){
        const int v = *it;
        const int parent = info.parent[v];
        if(parent != -1) info.height[parent] = std::max(info.height[parent], info.height[v] + 1);
    }
    info.max_height = info.height[root];
    return info;
}

// Compresses all rooted-subtree types in a rooted forest. A block contains
// vertices of one subtree height and is refined by the multiplicity of every
// already-finalized child type. Only vertices touched by the current child
// type are visited, so the total work is linear in the number of forest edges.
inline std::vector<int> rooted_labels_from_forest(
    const std::vector<const RootedTreeInfo*>& forest
){
    int n = 0;
    int max_height = 0;
    for(const RootedTreeInfo* info: forest){
        const std::size_t size = info->parent.size();
        if(size > static_cast<std::size_t>(std::numeric_limits<int>::max() - n))[[unlikely]]{
            throw std::length_error(
                "library assertion fault: too many vertices "
                "(rooted tree isomorphism)."
            );
        }
        n += static_cast<int>(size);
        max_height = std::max(max_height, info->max_height);
    }
    if(n == 0){
        return {};
    }

    std::vector<int> parent(n, -1), block(n), block_size(n, 0);
    int offset = 0;
    for(const RootedTreeInfo* info: forest){
        const int size = static_cast<int>(info->parent.size());
        for(int v = 0; v < size; ++v){
            const int height = info->height[v];
            block[offset + v] = height;
            ++block_size[height];
            if(info->parent[v] != -1){
                parent[offset + v] = offset + info->parent[v];
            }
        }
        offset += size;
    }

    std::vector<int> by_height(n);
    std::vector<int> height_offsets(static_cast<std::size_t>(max_height) + 2);
    int end = 0;
    for(int height = 0; height <= max_height; ++height){
        end += block_size[height];
        height_offsets[height] = end;
    }
    height_offsets.back() = n;
    for(int v = n; v-- > 0;){
        by_height[--height_offsets[block[v]]] = v;
    }
    int next_block = max_height + 1;

    std::vector<int> label(n, 0);
    int next_label = 0;

    std::vector<int> member_head(n, -1), member_next(n, -1);
    std::vector<int> touched_head(n, -1), touched_next(n, -1);
    std::vector<int> multiplicity(n, 0), count_next(n, -1);
    std::vector<int> count_head(static_cast<std::size_t>(n) + 1, -1);
    std::vector<int> active_classes, touched_parents, active_blocks;

    for(int current_height = 0; current_height <= max_height; ++current_height){
        active_classes.clear();
        for(int i = height_offsets[current_height]; i < height_offsets[current_height + 1]; ++i){
            const int v = by_height[i];
            const int b = block[v];
            if(member_head[b] == -1){
                active_classes.push_back(b);
            }
            member_next[v] = member_head[b];
            member_head[b] = v;
        }

        for(int child_class: active_classes){
            ++next_label;
            touched_parents.clear();
            for(int v = member_head[child_class]; v != -1; v = member_next[v]){
                label[v] = next_label;
                const int p = parent[v];
                if(p == -1){
                    continue;
                }
                if(multiplicity[p] == 0){
                    touched_parents.push_back(p);
                }
                ++multiplicity[p];
            }
            active_blocks.clear();
            for(int p: touched_parents){
                const int b = block[p];
                if(touched_head[b] == -1){
                    active_blocks.push_back(b);
                }
                touched_next[p] = touched_head[b];
                touched_head[b] = p;
            }

            for(int b: active_blocks){
                int touched_size = 0;
                int max_count = 0;
                for(int p = touched_head[b]; p != -1; p = touched_next[p]){
                    ++touched_size;
                    max_count = std::max(max_count, multiplicity[p]);
                    count_next[p] = count_head[multiplicity[p]];
                    count_head[multiplicity[p]] = p;
                }

                const bool has_zero_group = block_size[b] != touched_size;
                int retained_count = 0;
                if(has_zero_group){
                    block_size[b] -= touched_size;
                }else{
                    retained_count = 1;
                    while(count_head[retained_count] == -1){
                        ++retained_count;
                    }
                    block_size[b] = 0;
                }

                for(int count = 1; count <= max_count; ++count){
                    if(count_head[count] == -1){
                        continue;
                    }
                    int size = 0;
                    for(int p = count_head[count]; p != -1; p = count_next[p]){
                        ++size;
                    }
                    if(count == retained_count){
                        block_size[b] = size;
                    }else{
                        if(next_block >= n)[[unlikely]]{
                            throw std::logic_error(
                                "library assertion fault: invalid partition "
                                "(rooted tree isomorphism)."
                            );
                        }
                        const int new_block = next_block++;
                        block_size[new_block] = size;
                        for(int p = count_head[count]; p != -1; p = count_next[p]){
                            block[p] = new_block;
                        }
                    }
                    count_head[count] = -1;
                }
                touched_head[b] = -1;
            }

            for(int p: touched_parents){
                multiplicity[p] = 0;
            }
            member_head[child_class] = -1;
        }
    }
    return label;
}

inline std::vector<int> rooted_labels_from_info(const RootedTreeInfo& info){
    return rooted_labels_from_forest({&info});
}

inline std::pair<std::vector<int>, std::vector<int>> rooted_labels_pair(
    const RootedTreeInfo& a,
    const RootedTreeInfo& b
){
    const std::vector<int> labels = rooted_labels_from_forest({&a, &b});
    const int size_a = static_cast<int>(a.parent.size());
    return {
        std::vector<int>(labels.begin(), labels.begin() + size_a),
        std::vector<int>(labels.begin() + size_a, labels.end())
    };
}

}

inline std::vector<int> tree_centers(const std::vector<std::vector<int>>& graph){
    if(graph.empty()) return {};
    tree_isomorphism_detail::traverse_tree(
        graph,
        0,
        "library assertion fault: graph is not a tree (tree_centers)."
    );
    const int n = static_cast<int>(graph.size());
    if(n <= 2){
        std::vector<int> res(n);
        for(int i = 0; i < n; i++){
            res[i] = i;
        }
        return res;
    }

    std::vector<int> degree(n), leaves;
    leaves.reserve(n);
    for(int v = 0; v < n; v++){
        degree[v] = static_cast<int>(
            graph[static_cast<std::size_t>(v)].size()
        );
        if(degree[v] <= 1){
            leaves.push_back(v);
        }
    }

    int remain = n;
    std::size_t first = 0;
    while(remain > 2){
        const std::size_t last = leaves.size();
        remain -= static_cast<int>(last - first);
        for(; first < last; ++first){
            const int v = leaves[first];
            for(int to: graph[v]){
                if(--degree[to] == 1){
                    leaves.push_back(to);
                }
            }
        }
    }
    std::vector<int> centers(leaves.begin() + static_cast<std::ptrdiff_t>(first), leaves.end());
    std::sort(centers.begin(), centers.end());
    return centers;
}

inline std::vector<int> rooted_tree_isomorphism_labels(
    const std::vector<std::vector<int>>& graph,
    int root = 0
){
    auto info = tree_isomorphism_detail::build_rooted_tree(
        graph,
        root,
        "library assertion fault: graph is not a tree (rooted_tree_isomorphism_labels)."
    );
    return tree_isomorphism_detail::rooted_labels_from_info(info);
}

inline bool rooted_tree_isomorphic(
    const std::vector<std::vector<int>>& a,
    int root_a,
    const std::vector<std::vector<int>>& b,
    int root_b
){
    if(a.size() != b.size()){
        return false;
    }
    if(a.empty()){
        return true;
    }
    auto info_a = tree_isomorphism_detail::build_rooted_tree(
        a,
        root_a,
        "library assertion fault: graph is not a tree (rooted_tree_isomorphic)."
    );
    auto info_b = tree_isomorphism_detail::build_rooted_tree(
        b,
        root_b,
        "library assertion fault: graph is not a tree (rooted_tree_isomorphic)."
    );
    auto [label_a, label_b] = tree_isomorphism_detail::rooted_labels_pair(info_a, info_b);
    return label_a[root_a] == label_b[root_b];
}

inline bool tree_isomorphic(
    const std::vector<std::vector<int>>& a,
    const std::vector<std::vector<int>>& b
){
    if(a.size() != b.size()){
        return false;
    }
    if(a.empty()){
        return true;
    }

    const auto center_a = tree_centers(a);
    const auto center_b = tree_centers(b);
    if(center_a.empty() || center_b.empty())[[unlikely]]{
        throw std::logic_error(
            "library assertion fault: empty center set "
            "(tree_isomorphic)."
        );
    }
    if(center_a.size() != center_b.size()){
        return false;
    }
    if(center_a.size() == 1){
        return rooted_tree_isomorphic(a, center_a[0], b, center_b[0]);
    }
    return rooted_tree_isomorphic(a, center_a[0], b, center_b[0])
        || rooted_tree_isomorphic(a, center_a[0], b, center_b[1]);
}

#endif  // CPPLIB_SRC_ALGORITHM_TREE_ISOMORPHISM_TREE_ISOMORPHISM_HPP_INCLUDED
