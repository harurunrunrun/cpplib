#ifndef CPPLIB_SRC_ALGORITHM_MATCHING_GENERAL_INCREMENTAL_TREE_SET_UNION_INTERNAL_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATCHING_GENERAL_INCREMENTAL_TREE_SET_UNION_INTERNAL_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

namespace general_matching_detail{

class IncrementalTreeSetUnion{
    struct NodeInfo{
        int micro = -1;
        int number = 0;
        int tree_parent = -1;
        int depth = 0;
        bool active = false;
        bool linked = false;
    };

    struct Microset{
        int root = -1;
        std::vector<int> nodes;
        std::uint64_t parent_code = 0;
        std::uint64_t mark_code = 0;
    };

    struct NewMicroset{
        int root;
        std::vector<int> nodes;
    };

    int capacity_;
    int block_size_;
    int nodes_per_block_;
    int parent_field_bits_;
    std::uint64_t parent_field_mask_;
    std::vector<unsigned char> answer_;
    std::vector<NodeInfo> node_;
    std::vector<Microset> microsets_;
    std::vector<int> local_number_;
    std::vector<int> pending_path_;

    std::vector<int> macro_parent_;
    std::vector<int> macro_size_;
    std::vector<int> macro_top_;
    std::vector<char> macro_active_;

    static int ceil_log2(int value){
        int result = 0;
        int power = 1;
        while(power < value){
            power <<= 1;
            result++;
        }
        return result;
    }

    static bool table_cell_count(int block_size, std::size_t& result){
        const int count = block_size - 1;
        const int field_bits = ceil_log2(block_size);
        const int total_bits = count * (field_bits + 1);
        if(total_bits < 0 || 62 < total_bits) return false;
        const std::uint64_t states = std::uint64_t{1} << total_bits;
        if(states > std::numeric_limits<std::size_t>::max()
                / static_cast<std::size_t>(count)){
            return false;
        }
        result = static_cast<std::size_t>(states)
            * static_cast<std::size_t>(count);
        return true;
    }

    void choose_block_size(){
        block_size_ = 4;
        const std::size_t budget = std::max<std::size_t>(
            1536, static_cast<std::size_t>(capacity_)
        );
        for(int candidate = 5; candidate <= 63; candidate++){
            std::size_t cells = 0;
            if(!table_cell_count(candidate, cells) || budget < cells) break;
            block_size_ = candidate;
        }
        nodes_per_block_ = block_size_ - 1;
        parent_field_bits_ = ceil_log2(block_size_);
        parent_field_mask_ =
            (std::uint64_t{1} << parent_field_bits_) - 1;
    }

    void build_answer_table(){
        std::size_t cell_count = 0;
        if(!table_cell_count(block_size_, cell_count)){
            throw std::length_error(
                "IncrementalTreeSetUnion: tree-set-union table is too large"
            );
        }
        answer_.assign(cell_count, 0);

        const int count = nodes_per_block_;
        const int parent_bits = count * parent_field_bits_;
        const std::uint64_t parent_table_count =
            std::uint64_t{1} << parent_bits;
        const std::uint64_t mark_table_count =
            std::uint64_t{1} << count;
        std::vector<int> parent(static_cast<std::size_t>(count + 1), 0);
        std::vector<int> memo(static_cast<std::size_t>(count + 1), -1);
        std::vector<int> path;
        path.reserve(static_cast<std::size_t>(count));

        for(std::uint64_t parent_code = 0;
                parent_code < parent_table_count; parent_code++){
            bool valid = true;
            for(int number = 1; number <= count; number++){
                const int value = static_cast<int>(
                    (parent_code
                        >> ((number - 1) * parent_field_bits_))
                    & parent_field_mask_
                );
                parent[static_cast<std::size_t>(number)] = value;
                if(count < value) valid = false;
            }
            if(valid){
                for(int start = 1; start <= count && valid; start++){
                    int current = start;
                    for(int steps = 0; current != 0 && steps <= count;
                            steps++){
                        current = parent[static_cast<std::size_t>(current)];
                        if(steps == count) valid = false;
                    }
                }
            }
            if(!valid) continue;

            for(std::uint64_t marks = 0; marks < mark_table_count; marks++){
                std::fill(memo.begin(), memo.end(), -1);
                memo[0] = 0;
                for(int start = 1; start <= count; start++){
                    if(memo[static_cast<std::size_t>(start)] != -1) continue;
                    path.clear();
                    int current = start;
                    while(current != 0
                            && memo[static_cast<std::size_t>(current)] == -1){
                        path.push_back(current);
                        memo[static_cast<std::size_t>(current)] = -2;
                        current = parent[static_cast<std::size_t>(current)];
                    }
                    int nearest = memo[static_cast<std::size_t>(current)];
                    for(auto iterator = path.rbegin(); iterator != path.rend();
                            ++iterator){
                        const int vertex = *iterator;
                        if(((marks >> (vertex - 1)) & 1U) == 0) nearest = vertex;
                        memo[static_cast<std::size_t>(vertex)] = nearest;
                    }
                }
                const std::uint64_t state =
                    (parent_code << count) | marks;
                const std::size_t offset = static_cast<std::size_t>(state)
                    * static_cast<std::size_t>(count);
                for(int number = 1; number <= count; number++){
                    answer_[offset + static_cast<std::size_t>(number - 1)] =
                        static_cast<unsigned char>(
                            memo[static_cast<std::size_t>(number)]
                        );
                }
            }
        }
    }

    void macro_make(int vertex){
        if(macro_active_[static_cast<std::size_t>(vertex)]) return;
        macro_active_[static_cast<std::size_t>(vertex)] = 1;
        macro_parent_[static_cast<std::size_t>(vertex)] = vertex;
        macro_size_[static_cast<std::size_t>(vertex)] = 1;
        macro_top_[static_cast<std::size_t>(vertex)] = vertex;
    }

    int macro_representative(int vertex){
        int root = vertex;
        while(macro_parent_[static_cast<std::size_t>(root)] != root){
            root = macro_parent_[static_cast<std::size_t>(root)];
        }
        while(macro_parent_[static_cast<std::size_t>(vertex)] != root){
            const int next = macro_parent_[static_cast<std::size_t>(vertex)];
            macro_parent_[static_cast<std::size_t>(vertex)] = root;
            vertex = next;
        }
        return root;
    }

    int macro_name(int vertex){
        return macro_top_[static_cast<std::size_t>(macro_representative(vertex))];
    }

    void macro_unite(int first, int second){
        int left = macro_representative(first);
        int right = macro_representative(second);
        if(left == right) return;
        if(macro_size_[static_cast<std::size_t>(left)]
                < macro_size_[static_cast<std::size_t>(right)]){
            std::swap(left, right);
        }
        macro_parent_[static_cast<std::size_t>(right)] = left;
        macro_size_[static_cast<std::size_t>(left)] +=
            macro_size_[static_cast<std::size_t>(right)];
        const int left_top = macro_top_[static_cast<std::size_t>(left)];
        const int right_top = macro_top_[static_cast<std::size_t>(right)];
        if(node_[static_cast<std::size_t>(right_top)].depth
                < node_[static_cast<std::size_t>(left_top)].depth){
            macro_top_[static_cast<std::size_t>(left)] = right_top;
        }
    }

    int micro_find(int vertex) const{
        const NodeInfo& info = node_[static_cast<std::size_t>(vertex)];
        const Microset& micro =
            microsets_[static_cast<std::size_t>(info.micro)];
        const std::uint64_t state =
            (micro.parent_code << nodes_per_block_) | micro.mark_code;
        const std::size_t offset = static_cast<std::size_t>(state)
            * static_cast<std::size_t>(nodes_per_block_)
            + static_cast<std::size_t>(info.number - 1);
        const int answer = answer_[offset];
        if(answer == 0) return micro.root;
        return micro.nodes[static_cast<std::size_t>(answer - 1)];
    }

    bool same_micro(int left, int right) const{
        return 0 <= left && 0 <= right
            && node_[static_cast<std::size_t>(left)].micro
                == node_[static_cast<std::size_t>(right)].micro;
    }

    void install_microset(int identifier, NewMicroset group){
        Microset micro;
        micro.root = group.root;
        micro.nodes = std::move(group.nodes);
        for(std::size_t index = 0; index < micro.nodes.size(); index++){
            local_number_[static_cast<std::size_t>(micro.nodes[index])] =
                static_cast<int>(index) + 1;
        }
        for(std::size_t index = 0; index < micro.nodes.size(); index++){
            const int vertex = micro.nodes[index];
            NodeInfo& info = node_[static_cast<std::size_t>(vertex)];
            info.micro = identifier;
            info.number = static_cast<int>(index) + 1;
            const int parent_vertex = info.tree_parent;
            const int parent_number = parent_vertex < 0
                ? 0
                : local_number_[static_cast<std::size_t>(parent_vertex)];
            micro.parent_code |=
                static_cast<std::uint64_t>(parent_number)
                << (index * static_cast<std::size_t>(parent_field_bits_));
            if(info.linked){
                micro.mark_code |= std::uint64_t{1} << index;
            }
        }
        for(int vertex: micro.nodes){
            local_number_[static_cast<std::size_t>(vertex)] = 0;
        }
        if(identifier == static_cast<int>(microsets_.size())){
            microsets_.push_back(std::move(micro));
        }else{
            microsets_[static_cast<std::size_t>(identifier)] = std::move(micro);
        }
        if(0 <= group.root) macro_make(group.root);
    }

    void split_microset(int identifier){
        const int old_root =
            microsets_[static_cast<std::size_t>(identifier)].root;
        const std::vector<int> old_nodes =
            microsets_[static_cast<std::size_t>(identifier)].nodes;
        const int count = static_cast<int>(old_nodes.size());

        for(int index = 0; index < count; index++){
            local_number_[static_cast<std::size_t>(
                old_nodes[static_cast<std::size_t>(index)]
            )] = index + 1;
        }
        std::vector<std::vector<int>> children(static_cast<std::size_t>(count));
        std::vector<int> roots;
        for(int index = 0; index < count; index++){
            const int parent_vertex = node_[static_cast<std::size_t>(
                old_nodes[static_cast<std::size_t>(index)]
            )].tree_parent;
            const int parent_number = parent_vertex < 0
                ? 0
                : local_number_[static_cast<std::size_t>(parent_vertex)];
            if(parent_number == 0){
                roots.push_back(index);
            }else{
                children[static_cast<std::size_t>(parent_number - 1)]
                    .push_back(index);
            }
        }
        for(int vertex: old_nodes){
            local_number_[static_cast<std::size_t>(vertex)] = 0;
        }

        std::vector<int> order;
        order.reserve(static_cast<std::size_t>(count));
        std::vector<int> stack = roots;
        while(!stack.empty()){
            const int vertex = stack.back();
            stack.pop_back();
            order.push_back(vertex);
            for(int child: children[static_cast<std::size_t>(vertex)]){
                stack.push_back(child);
            }
        }
        std::reverse(order.begin(), order.end());

        const int threshold = std::max(2, (block_size_ + 2) / 4);
        std::vector<int> next(static_cast<std::size_t>(count), -1);
        std::vector<int> head(static_cast<std::size_t>(count), -1);
        std::vector<int> tail(static_cast<std::size_t>(count), -1);
        std::vector<int> residual_size(static_cast<std::size_t>(count), 0);
        std::vector<NewMicroset> groups;

        auto materialize = [&](int root, int first){
            NewMicroset group{root, {}};
            for(int current = first; current != -1;
                    current = next[static_cast<std::size_t>(current)]){
                group.nodes.push_back(old_nodes[static_cast<std::size_t>(current)]);
            }
            groups.push_back(std::move(group));
        };

        for(int vertex: order){
            head[static_cast<std::size_t>(vertex)] = vertex;
            tail[static_cast<std::size_t>(vertex)] = vertex;
            residual_size[static_cast<std::size_t>(vertex)] = 1;
            for(int child: children[static_cast<std::size_t>(vertex)]){
                next[static_cast<std::size_t>(
                    tail[static_cast<std::size_t>(vertex)]
                )] = head[static_cast<std::size_t>(child)];
                tail[static_cast<std::size_t>(vertex)] =
                    tail[static_cast<std::size_t>(child)];
                residual_size[static_cast<std::size_t>(vertex)] +=
                    residual_size[static_cast<std::size_t>(child)];
                if(threshold
                        <= residual_size[static_cast<std::size_t>(vertex)]){
                    const int first = next[static_cast<std::size_t>(vertex)];
                    next[static_cast<std::size_t>(vertex)] = -1;
                    materialize(old_nodes[static_cast<std::size_t>(vertex)], first);
                    tail[static_cast<std::size_t>(vertex)] = vertex;
                    residual_size[static_cast<std::size_t>(vertex)] = 1;
                }
            }
        }

        int external_head = -1;
        int external_tail = -1;
        int external_size = 1;
        for(int root_index: roots){
            if(external_head == -1){
                external_head = head[static_cast<std::size_t>(root_index)];
            }else{
                next[static_cast<std::size_t>(external_tail)] =
                    head[static_cast<std::size_t>(root_index)];
            }
            external_tail = tail[static_cast<std::size_t>(root_index)];
            external_size += residual_size[static_cast<std::size_t>(root_index)];
            if(threshold <= external_size){
                materialize(old_root, external_head);
                external_head = -1;
                external_tail = -1;
                external_size = 1;
            }
        }
        if(external_head != -1) materialize(old_root, external_head);

        int reuse = -1;
        for(int index = static_cast<int>(groups.size()) - 1; 0 <= index; index--){
            if(groups[static_cast<std::size_t>(index)].root == old_root){
                reuse = index;
                break;
            }
        }
        if(reuse == -1){
            throw std::logic_error(
                "IncrementalTreeSetUnion: invalid tree-set-union split"
            );
        }

        NewMicroset reused = std::move(groups[static_cast<std::size_t>(reuse)]);
        for(int index = 0; index < static_cast<int>(groups.size()); index++){
            if(index == reuse) continue;
            const int new_identifier = static_cast<int>(microsets_.size());
            install_microset(
                new_identifier, std::move(groups[static_cast<std::size_t>(index)])
            );
        }
        install_microset(identifier, std::move(reused));
    }

    void install_leaf(int child){
        NodeInfo& child_info = node_[static_cast<std::size_t>(child)];
        const NodeInfo& parent_info =
            node_[static_cast<std::size_t>(child_info.tree_parent)];
        const int identifier = parent_info.micro;
        Microset& micro = microsets_[static_cast<std::size_t>(identifier)];
        const int number = static_cast<int>(micro.nodes.size()) + 1;
        child_info.micro = identifier;
        child_info.number = number;
        micro.nodes.push_back(child);
        if(number <= nodes_per_block_){
            micro.parent_code |=
                static_cast<std::uint64_t>(parent_info.number)
                << ((number - 1) * parent_field_bits_);
        }
        if(static_cast<int>(micro.nodes.size()) == block_size_){
            split_microset(identifier);
        }
    }

public:
    explicit IncrementalTreeSetUnion(int capacity)
        : capacity_(capacity), block_size_(0), nodes_per_block_(0),
          parent_field_bits_(0), parent_field_mask_(0),
          node_(static_cast<std::size_t>(capacity)),
          local_number_(static_cast<std::size_t>(capacity), 0),
          macro_parent_(static_cast<std::size_t>(capacity), -1),
          macro_size_(static_cast<std::size_t>(capacity), 0),
          macro_top_(static_cast<std::size_t>(capacity), -1),
          macro_active_(static_cast<std::size_t>(capacity), 0){
        choose_block_size();
        build_answer_table();
    }

    void reset(int root){
        pending_path_.clear();
        std::fill(node_.begin(), node_.end(), NodeInfo{});
        std::fill(macro_parent_.begin(), macro_parent_.end(), -1);
        std::fill(macro_size_.begin(), macro_size_.end(), 0);
        std::fill(macro_top_.begin(), macro_top_.end(), -1);
        std::fill(macro_active_.begin(), macro_active_.end(), 0);
        microsets_.clear();
        Microset initial;
        initial.nodes.push_back(root);
        microsets_.push_back(std::move(initial));
        NodeInfo& info = node_[static_cast<std::size_t>(root)];
        info.micro = 0;
        info.number = 1;
        info.depth = 0;
        info.active = true;
    }

    void grow(int parent, int child){
        const NodeInfo& parent_info = node_[static_cast<std::size_t>(parent)];
        NodeInfo& child_info = node_[static_cast<std::size_t>(child)];
        if(!parent_info.active || child_info.active){
            throw std::logic_error(
                "IncrementalTreeSetUnion: invalid tree-set-union grow"
            );
        }
        child_info.tree_parent = parent;
        child_info.depth = parent_info.depth + 1;
        child_info.active = true;
    }

    void link(int vertex){
        NodeInfo& info = node_[static_cast<std::size_t>(vertex)];
        if(!info.active || info.linked || info.tree_parent == -1){
            throw std::logic_error(
                "IncrementalTreeSetUnion: invalid tree-set-union link"
            );
        }
        // The installed vertices form a subtree containing the root. Only
        // linked vertices need a lookup, so install their ancestors on demand.
        int current = vertex;
        while(node_[static_cast<std::size_t>(current)].micro == -1){
            pending_path_.push_back(current);
            current = node_[static_cast<std::size_t>(current)].tree_parent;
        }
        while(!pending_path_.empty()){
            install_leaf(pending_path_.back());
            pending_path_.pop_back();
        }
        info.linked = true;
        Microset& micro = microsets_[static_cast<std::size_t>(info.micro)];
        micro.mark_code |= std::uint64_t{1} << (info.number - 1);
    }

    int find(int vertex){
        if(!node_[static_cast<std::size_t>(vertex)].linked) return vertex;
        int answer = micro_find(vertex);
        if(!same_micro(vertex, answer)){
            if(answer < 0 || !macro_active_[static_cast<std::size_t>(answer)]){
                throw std::logic_error(
                    "IncrementalTreeSetUnion: invalid tree-set-union root"
                );
            }
            int current = macro_name(answer);
            while(true){
                answer = micro_find(current);
                if(same_micro(current, answer)) break;
                if(answer < 0
                        || !macro_active_[static_cast<std::size_t>(answer)]){
                    throw std::logic_error(
                        "IncrementalTreeSetUnion: invalid tree-set-union ascent"
                    );
                }
                macro_unite(answer, current);
                current = macro_name(answer);
            }
        }
        return answer;
    }
};

}  // namespace general_matching_detail

#endif  // CPPLIB_SRC_ALGORITHM_MATCHING_GENERAL_INCREMENTAL_TREE_SET_UNION_INTERNAL_HPP_INCLUDED
