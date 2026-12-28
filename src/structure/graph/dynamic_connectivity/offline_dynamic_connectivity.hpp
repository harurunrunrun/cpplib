#ifndef CPPLIB_SRC_STRUCTURE_GRAPH_DYNAMIC_CONNECTIVITY_OFFLINE_DYNAMIC_CONNECTIVITY_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_GRAPH_DYNAMIC_CONNECTIVITY_OFFLINE_DYNAMIC_CONNECTIVITY_HPP_INCLUDED

#include "../../array/static_or_vector.hpp"

#include <algorithm>
#include <array>
#include <map>
#include <memory>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <vector>
#include "../../dsu/rollback/rollback_dsu.hpp"

template<int MAX_SIZE = -1, int MAX_TIME = -1, int MAX_HISTORY = -1>
struct OfflineDynamicConnectivity{
    static_assert(MAX_SIZE == -1 || MAX_SIZE > 0);
    static_assert(MAX_TIME == -1 || MAX_TIME > 0);
    static_assert(MAX_HISTORY >= -1);

    struct Edge{
        int u;
        int v;
    };

private:
    static constexpr std::ptrdiff_t SEG_SIZE = static_cast<std::ptrdiff_t>(MAX_TIME) * 2 + 1;

    struct Interval{
        int begin, end;
        Edge edge;
    };

    struct Starts{
        int first;
        std::vector<int> extra;
        explicit Starts(int time): first(time){}
    };

    struct State{
        cpplib_detail::StaticOrVector<std::size_t, (MAX_TIME < 0 ? -1 : SEG_SIZE)> end;
        std::vector<Edge> edges;
        std::vector<Interval> closed;
        std::map<std::pair<int, int>, Starts> active;
    };

    int _n = 0;
    int _time_size = 0;
    bool built = false;
    std::unique_ptr<State> state;
    std::unique_ptr<RollbackDSU<MAX_SIZE, MAX_HISTORY>> dsu;

    void check_vertex(int v, const char* message) const{
        if(v < 0 || _n <= v)[[unlikely]] throw std::runtime_error(message);
    }
    void check_time(int t, const char* message) const{
        if(t < 0 || _time_size <= t)[[unlikely]] throw std::runtime_error(message);
    }
    void check_not_built(const char* message) const{
        if(built)[[unlikely]] throw std::runtime_error(message);
    }
    std::pair<int, int> normalize(int u, int v) const{
        check_vertex(u, "library assertion fault: range violation (edge).");
        check_vertex(v, "library assertion fault: range violation (edge).");
        if(v < u) std::swap(u, v);
        return {u, v};
    }
    // Preorder numbering: a subtree with k time points has 2*k - 1 nodes.
    static int right_child(int node, int left, int mid){
        return node + 2 * (mid - left);
    }
    template<class Visit>
    static void cover(int ql, int qr, int node, int nl, int nr, Visit& visit){
        // Descend to the first split, then follow only the two boundary paths.
        while(ql > nl || qr < nr){
            const int mid = (nl + nr) >> 1;
            if(qr <= mid){
                ++node;
                nr = mid;
            }else if(mid <= ql){
                node = right_child(node, nl, mid);
                nl = mid;
            }else{
                int left = node + 1, right = right_child(node, nl, mid);
                int end = mid;
                while(nl < ql){
                    const int m = (nl + end) >> 1;
                    if(ql < m){
                        visit(right_child(left, nl, m));
                        ++left;
                        end = m;
                    }else{
                        left = right_child(left, nl, m);
                        nl = m;
                    }
                }
                visit(left);
                int begin = mid;
                while(qr < nr){
                    const int m = (begin + nr) >> 1;
                    if(qr <= m){
                        ++right;
                        nr = m;
                    }else{
                        visit(right + 1);
                        right = right_child(right, begin, m);
                        begin = m;
                    }
                }
                visit(right);
                return;
            }
        }
        visit(node);
    }
    void build(){
        if(built) return;
        if(state->closed.empty() && state->active.empty()){
            built = true;
            return;
        }
        const auto intervals = [&](auto visit){
            for(const auto& interval: state->closed) visit(interval);
            for(const auto& [edge, starts]: state->active){
                if(edge.first == edge.second) continue;
                visit(Interval{starts.first, _time_size, {edge.first, edge.second}});
                for(int begin: starts.extra) visit(Interval{begin, _time_size, {edge.first, edge.second}});
            }
        };
        const auto table_size = static_cast<std::size_t>(_time_size) * 2 + 1;
        auto& end = state->end;
        end.resize(table_size);
        std::fill_n(end.begin(), table_size, std::size_t(0));
        const auto count_event = [&](int node){ ++end[node + 1]; };
        intervals([&](const Interval& interval){
            cover(interval.begin, interval.end, 1, 0, _time_size, count_event);
        });
        std::partial_sum(end.begin(), end.begin() + table_size, end.begin());
        std::vector<Edge> edges(end[table_size - 1]);
        // Keep the same edge order within each node, including parallel edges.
        intervals([&](const Interval& interval){
            const auto place_event = [&](int node){ edges[end[node]++] = interval.edge; };
            cover(interval.begin, interval.end, 1, 0, _time_size, place_event);
        });

        state->edges.swap(edges);
        std::vector<Interval>().swap(state->closed);
        state->active.clear();
        built = true;
    }

    template<class F>
    void dfs(int node, int l, int r, F& f){
        int snapshot = dsu->snapshot();
        for(std::size_t i = state->end[node - 1]; i < state->end[node]; ++i){
            const Edge& edge = state->edges[i];
            dsu->merge(edge.u, edge.v);
        }
        if(r - l == 1){
            f(l, *dsu);
        }else{
            int mid = (l + r) >> 1;
            dfs(node + 1, l, mid, f);
            dfs(right_child(node, l, mid), mid, r, f);
        }
        dsu->rollback(snapshot);
    }

public:
    explicit OfflineDynamicConnectivity(int n = (MAX_SIZE < 0 ? 0 : MAX_SIZE), int time_size = (MAX_TIME < 0 ? 0 : MAX_TIME)):
        _n(n), _time_size(time_size), state(nullptr), dsu(nullptr){
        if(n < 0 || (MAX_SIZE >= 0 && MAX_SIZE < n))[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (constructor).");
        }
        if(time_size < 0 || (MAX_TIME >= 0 && MAX_TIME < time_size))[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (constructor).");
        }
        if(time_size > (std::numeric_limits<int>::max() - 5) / 4)
            throw std::length_error("offline connectivity time index overflow");
        state = std::make_unique<State>();
    }

    OfflineDynamicConnectivity(const OfflineDynamicConnectivity&) = delete;
    OfflineDynamicConnectivity& operator=(const OfflineDynamicConnectivity&) = delete;
    OfflineDynamicConnectivity(OfflineDynamicConnectivity&&) = default;
    OfflineDynamicConnectivity& operator=(OfflineDynamicConnectivity&&) = default;

    int size() const{ return _n; }
    int time_size() const{ return _time_size; }

    void add_edge(int time, int u, int v){
        check_not_built("library assertion fault: already built (add_edge).");
        check_time(time, "library assertion fault: range violation (add_edge).");
        auto edge = normalize(u, v);
        auto [it, inserted] = state->active.try_emplace(edge, time);
        if(!inserted) it->second.extra.push_back(time);
    }
    void erase_edge(int time, int u, int v){
        check_not_built("library assertion fault: already built (erase_edge).");
        check_time(time, "library assertion fault: range violation (erase_edge).");
        auto edge = normalize(u, v);
        auto it = state->active.find(edge);
        if(it == state->active.end())[[unlikely]]{
            throw std::runtime_error("library assertion fault: edge is not active (erase_edge).");
        }
        auto& extra = it->second.extra;
        const int begin = extra.empty() ? it->second.first : extra.back();
        if(begin < time && edge.first != edge.second){
            state->closed.push_back({begin, time, {edge.first, edge.second}});
        }
        if(extra.empty()) state->active.erase(it);
        else extra.pop_back();
    }

    template<class F>
    void run(F&& f){
        build();
        dsu = std::make_unique<RollbackDSU<MAX_SIZE, MAX_HISTORY>>(_n);
        if(state->edges.empty()){
            for(int time = 0; time < _time_size; ++time){
                const int snapshot = dsu->snapshot();
                f(time, *dsu);
                dsu->rollback(snapshot);
            }
        }else{
            dfs(1, 0, _time_size, f);
        }
        dsu.reset();
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_GRAPH_DYNAMIC_CONNECTIVITY_OFFLINE_DYNAMIC_CONNECTIVITY_HPP_INCLUDED
