#ifndef CPPLIB_SRC_STRUCTURE_ORDERED_SET_INTEGER_PERSISTENT_MEX_MULTISET_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_ORDERED_SET_INTEGER_PERSISTENT_MEX_MULTISET_HPP_INCLUDED

#include <array>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <vector>

class PersistentMexMultiset{
    struct Node{
        int child[2] = {-1, -1};
        // Multiplicity at a leaf, number of distinct values at an internal node.
        std::size_t count = 0;

        std::size_t distinct() const{
            return child[0] == -1 ? static_cast<std::size_t>(count != 0) : count;
        }
    };
    struct Version{
        int root;
        std::size_t mex;
    };

    std::size_t universe_;
    std::size_t leaf_count_ = 1;
    std::vector<Node> nodes_;
    std::vector<Version> versions_;

    std::size_t first_missing(int root) const{
        std::size_t result = 0;
        for(std::size_t bit = leaf_count_ / 2; bit != 0; bit >>= 1){
            const auto& node = nodes_[static_cast<std::size_t>(root)];
            const bool full = nodes_[static_cast<std::size_t>(node.child[0])].distinct() == bit;
            if(full) result |= bit;
            root = node.child[full];
        }
        return result;
    }

    template<bool Insert>
    std::size_t update(std::size_t version, std::size_t value){
        validate_version(version);
        validate_value(value);
        Version next = versions_[version];
        std::array<int, std::numeric_limits<std::size_t>::digits> path;
        std::size_t depth = 0;
        int current = next.root;
        for(std::size_t bit = leaf_count_ / 2; bit != 0; bit >>= 1){
            const Node& node = nodes_[static_cast<std::size_t>(current)];
            if(!Insert && node.count == 0) break;
            path[depth++] = current;
            current = node.child[(value & bit) != 0];
        }
        Node copy = nodes_[static_cast<std::size_t>(current)];
        if(!Insert && copy.count == 0){
            versions_.push_back(next);
            return versions_.size() - 1;
        }

        const bool presence_changed = Insert ? copy.count == 0 : copy.count == 1;
        if(Insert) ++copy.count;
        else --copy.count;
        // Copy the path bottom-up. Only a transition between zero and nonzero
        // changes the number of distinct values in every ancestor.
        std::size_t pos = nodes_.size();
        nodes_.resize(pos + depth + 1);
        nodes_[pos] = copy;
        std::size_t index = value;
        while(depth > 0){
            Node& parent = nodes_[pos + 1];
            parent = nodes_[static_cast<std::size_t>(path[--depth])];
            parent.child[index & 1] = static_cast<int>(pos);
            index >>= 1;
            if(Insert) parent.count += presence_changed;
            else parent.count -= presence_changed;
            ++pos;
        }
        next.root = static_cast<int>(pos);

        if(Insert && value == next.mex){
            next.mex = nodes_[pos].distinct() == universe_ ? universe_ : first_missing(next.root);
        }else if(!Insert && presence_changed && value < next.mex){
            next.mex = value;
        }
        versions_.push_back(next);
        return versions_.size() - 1;
    }

    void validate_version(std::size_t version) const{
        if(version >= versions_.size()) throw std::out_of_range("PersistentMexMultiset: version is out of range");
    }

    void validate_value(std::size_t value) const{
        if(value >= universe_) throw std::out_of_range("PersistentMexMultiset: value is outside the universe");
    }

public:
    explicit PersistentMexMultiset(std::size_t universe): universe_(universe){
        while(leaf_count_ < universe_) leaf_count_ <<= 1;
        nodes_.resize(2 * leaf_count_ - 1);
        for(std::size_t i = 0; i < leaf_count_ - 1; ++i){
            nodes_[i].child[0] = static_cast<int>(2 * i + 1);
            nodes_[i].child[1] = static_cast<int>(2 * i + 2);
        }
        versions_.push_back({0, 0});
    }

    std::size_t universe() const noexcept{ return universe_; }
    std::size_t version_count() const noexcept{ return versions_.size(); }
    std::size_t node_count() const noexcept{ return nodes_.size(); }

    std::size_t count(std::size_t version, std::size_t value) const{
        validate_version(version);
        validate_value(value);
        int current = versions_[version].root;
        for(std::size_t bit = leaf_count_ / 2; bit != 0; bit >>= 1){
            current = nodes_[static_cast<std::size_t>(current)].child[(value & bit) != 0];
        }
        return nodes_[static_cast<std::size_t>(current)].count;
    }

    std::size_t insert(std::size_t version, std::size_t value){
        return update<true>(version, value);
    }

    std::size_t erase(std::size_t version, std::size_t value){
        return update<false>(version, value);
    }

    std::size_t distinct_size(std::size_t version) const{
        validate_version(version);
        return nodes_[static_cast<std::size_t>(versions_[version].root)].distinct();
    }

    std::size_t mex(std::size_t version) const{
        validate_version(version);
        return versions_[version].mex;
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_ORDERED_SET_INTEGER_PERSISTENT_MEX_MULTISET_HPP_INCLUDED
