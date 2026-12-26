#ifndef CPPLIB_SRC_STRUCTURE_CONVEX_HULL_TRICK_LI_CHAO_DYNAMIC_LI_CHAO_TREE_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_CONVEX_HULL_TRICK_LI_CHAO_DYNAMIC_LI_CHAO_TREE_HPP_INCLUDED

#include <algorithm>
#include <array>
#include "../../array/static_or_vector.hpp"
#include <limits>
#include <numeric>
#include <stdexcept>

template<long long X_MIN, long long X_MAX, int MAX_NODE = -1>
struct DynamicLiChaoTree{
    static_assert(X_MIN <= X_MAX);
    static_assert(MAX_NODE == -1 || MAX_NODE >= 0);

    static constexpr long long INF =
        std::numeric_limits<long long>::max() / 4;

    struct Line{
        long long a;
        long long b;

        __int128 eval128(long long x) const{
            return static_cast<__int128>(a) * x + b;
        }

        long long eval(long long x) const{
            __int128 y = eval128(x);
            if(y > std::numeric_limits<long long>::max()){
                return std::numeric_limits<long long>::max();
            }
            if(y < std::numeric_limits<long long>::min()){
                return std::numeric_limits<long long>::min();
            }
            return static_cast<long long>(y);
        }
    };

private:
    struct Node{
        Line line;
        int left;
        int right;
    };

    int root = -1;
    int node_count = 0;
    cpplib_detail::StaticOrVector<Node, MAX_NODE> nodes;

    static long long midpoint(long long l, long long r){
        return std::midpoint(l, r);
    }

    static bool less_at(const Line& f, const Line& g, long long x){
        return f.eval128(x) < g.eval128(x);
    }

    bool needs_new_node(Line line) const{
        int current = root;
        long long l = X_MIN;
        long long r = X_MAX;
        while(current != -1){
            long long m = midpoint(l, r);
            bool left_better = less_at(line, nodes[current].line, l);
            bool mid_better = less_at(line, nodes[current].line, m);
            if(mid_better) line = nodes[current].line;
            if(l == r) return false;
            if(left_better != mid_better){
                current = nodes[current].left;
                r = m;
            }else{
                current = nodes[current].right;
                l = m + 1;
            }
        }
        return true;
    }

    int new_node(Line line){
        if constexpr(MAX_NODE < 0) nodes.ensure(cpplib_detail::checked_int_size(static_cast<std::size_t>(node_count) + 1));
        if((MAX_NODE >= 0 && node_count >= MAX_NODE))[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: node capacity exceeded (add_line)."
            );
        }

        int res = node_count++;
        nodes[res] = {line, -1, -1};
        return res;
    }

public:
    int nodes_used() const{ return node_count; }
    bool empty() const{ return root == -1; }

    void add_line(long long a, long long b){
        add_line({a, b});
    }

    void add_line(Line line){
        if(node_count == MAX_NODE && needs_new_node(line))[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: node capacity exceeded (add_line)."
            );
        }
        if(root == -1){
            root = new_node(line);
            return;
        }
        int current = root;
        long long l = X_MIN, r = X_MAX;
        while(true){
            const long long m = midpoint(l, r);
            const bool left_better = less_at(line, nodes[current].line, l);
            const bool mid_better = less_at(line, nodes[current].line, m);
            if(mid_better) std::swap(line, nodes[current].line);
            if(l == r) return;

            const bool left = left_better != mid_better;
            const int child = left ? nodes[current].left : nodes[current].right;
            if(child == -1){
                // new_node may reallocate nodes, so look up the parent afterwards.
                const int added = new_node(line);
                if(left) nodes[current].left = added;
                else nodes[current].right = added;
                return;
            }
            current = child;
            if(left) r = m;
            else l = m + 1;
        }
    }

    long long query(long long x) const{
        if(x < X_MIN || X_MAX < x)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: range violation (query)."
            );
        }

        if(root == -1) return INF;
        __int128 res = std::numeric_limits<long long>::max();
        int current = root;
        long long l = X_MIN;
        long long r = X_MAX;

        while(current != -1){
            res = std::min(res, nodes[current].line.eval128(x));
            if(l == r) break;

            long long m = midpoint(l, r);
            if(x <= m){
                current = nodes[current].left;
                r = m;
            }else{
                current = nodes[current].right;
                l = m + 1;
            }
        }

        if(res < std::numeric_limits<long long>::min()){
            return std::numeric_limits<long long>::min();
        }
        return static_cast<long long>(res);
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_CONVEX_HULL_TRICK_LI_CHAO_DYNAMIC_LI_CHAO_TREE_HPP_INCLUDED
