#ifndef CPPLIB_SRC_ALGORITHM_TREE_QUERY_TREE_PATH_XOR_BASIS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_TREE_QUERY_TREE_PATH_XOR_BASIS_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <limits>
#include <utility>
#include <stdexcept>
#include <vector>

template<int Bits = 64>
class TreePathXorBasis{
    static_assert(1 <= Bits && Bits <= 64);
public:
    using Basis = std::array<std::uint64_t, Bits>;

private:
    struct PrefixBasis{
        Basis values{};
        std::array<int, Bits> positions{};

        void insert(std::uint64_t value, int depth){
            while(value != 0){
                const int bit = std::bit_width(value) - 1;
                if(values[bit] == 0){
                    values[bit] = value;
                    positions[bit] = depth;
                    return;
                }
                // Keep the deepest row for each pivot. Rows at or below any
                // depth threshold then span that suffix of the root path.
                if(positions[bit] < depth){
                    std::swap(values[bit], value);
                    std::swap(positions[bit], depth);
                }
                value ^= values[bit];
            }
        }

        Basis suffix(int depth) const{
            Basis result{};
            for(int bit = 0; bit < Bits; ++bit){
                if(positions[bit] >= depth) result[bit] = values[bit];
            }
            return result;
        }

        void append(int depth, Basis& out) const{
            for(int bit = 0; bit < Bits; ++bit){
                if(positions[bit] < depth) continue;
                auto value = values[bit];
                while(value != 0){
                    const int pivot = std::bit_width(value) - 1;
                    if(out[pivot] == 0){
                        out[pivot] = value;
                        break;
                    }
                    value ^= out[pivot];
                }
            }
        }
    };

    int n_ = 0;
    std::vector<int> depth_;
    std::vector<std::vector<int>> up_;
    std::vector<PrefixBasis> prefix_;

    int ancestor(int u, int v) const{
        if(depth_[u] < depth_[v]) std::swap(u, v);
        unsigned difference = depth_[u] - depth_[v];
        for(; difference != 0; difference &= difference - 1){
            u = up_[std::countr_zero(difference)][u];
        }
        if(u == v) return u;
        for(int level = static_cast<int>(up_.size()); level-- > 0;){
            if(up_[level][u] != up_[level][v]){
                u = up_[level][u];
                v = up_[level][v];
            }
        }
        return up_[0][u];
    }

public:
    TreePathXorBasis() = default;
    TreePathXorBasis(const std::vector<std::vector<int>>& graph,
                     const std::vector<std::uint64_t>& values, int root = 0)
    {
        if(values.size() != graph.size()) throw std::invalid_argument("TreePathXorBasis: size mismatch");
        if(graph.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())){
            throw std::length_error("TreePathXorBasis: too many vertices");
        }
        n_ = static_cast<int>(graph.size());
        if constexpr(Bits < 64){
            for(const std::uint64_t value: values){
                if((value >> Bits) != 0) throw std::invalid_argument("TreePathXorBasis: value out of range");
            }
        }
        if(n_ == 0) return;
        if(root < 0 || root >= n_) throw std::out_of_range("TreePathXorBasis: invalid root");
        depth_.assign(n_, -1);
        prefix_.resize(n_);
        std::vector<int> parent(n_, root);
        std::vector<int> order{root};
        order.reserve(n_);
        depth_[root] = 0;
        prefix_[root].insert(values[root], 0);
        for(std::size_t i = 0; i < order.size(); ++i){
            const int v = order[i];
            for(int to: graph[v]){
                if(to < 0 || to >= n_) throw std::out_of_range("TreePathXorBasis: invalid edge");
                if(depth_[to] != -1) continue;
                depth_[to] = depth_[v] + 1;
                parent[to] = v;
                prefix_[to] = prefix_[v];
                prefix_[to].insert(values[to], depth_[to]);
                order.push_back(to);
            }
        }
        if(static_cast<int>(order.size()) != n_) throw std::invalid_argument("TreePathXorBasis: disconnected graph");
        const int levels = std::max(1, std::bit_width(static_cast<unsigned int>(depth_[order.back()])));
        up_.reserve(levels);
        up_.push_back(std::move(parent));
        for(int level = 1; level < levels; ++level){
            const auto& previous = up_.back();
            std::vector<int> next(n_);
            for(int v = 0; v < n_; ++v) next[v] = previous[previous[v]];
            up_.push_back(std::move(next));
        }
    }

    Basis path_basis(int u, int v) const{
        check(u);
        check(v);
        const int common = ancestor(u, v);
        if(common == u) return prefix_[v].suffix(depth_[u]);
        Basis result = prefix_[u].suffix(depth_[common]);
        if(common != v) prefix_[v].append(depth_[common], result);
        return result;
    }

    std::uint64_t maximum_xor(int u, int v, std::uint64_t seed = 0) const {
        const Basis basis = path_basis(u, v);
        for(int bit = Bits - 1; bit >= 0; --bit) seed = std::max(seed, seed ^ basis[bit]);
        return seed;
    }

private:
    void check(int v) const {
        if(v < 0 || v >= n_) throw std::out_of_range("TreePathXorBasis: invalid vertex");
    }
};

#endif  // CPPLIB_SRC_ALGORITHM_TREE_QUERY_TREE_PATH_XOR_BASIS_HPP_INCLUDED
