#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_COMPONENTS_ONLINE_SPARSE_GRID_CONNECTED_COMPONENTS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_COMPONENTS_ONLINE_SPARSE_GRID_CONNECTED_COMPONENTS_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <limits>
#include <map>
#include <set>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../../../../structure/graph/dynamic_connectivity/online_dynamic_connectivity.hpp"

struct OnlineSparseGridConnectedComponents{
private:
    using Position = std::pair<int, int>;
    using Edge = std::pair<int, int>;

    struct Cut{
        int references = 0;
        int vertex = -1;
    };

    struct Band{
        int bottom;
        int nearby_obstacles = 0;
        std::map<int, Cut> cuts;

        Band(int bottom, int width): bottom(bottom), cuts{{0, {}}, {width, {}}}{}
    };

    using Bands = std::map<int, Band>;

    int height, width, max_obstacles;
    OnlineDynamicConnectivity<> graph;
    Bands bands;
    std::set<Position> obstacles;
    int next_vertex = 0;
    std::vector<int> free_vertices;

    static int vertex_capacity(int limit){
        // At most 3 explicit rows and 6 extra cuts per obstacle, plus the empty bands.
        constexpr int max_vertices = std::numeric_limits<int>::max() / 3;
        if(limit < 0 || (max_vertices - 1) / 12 < limit)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (grid obstacle capacity).");
        }
        return 12 * limit + 1;
    }

    bool in_bounds(int row, int col) const{
        return 0 <= row && row < height && 0 <= col && col < width;
    }

    int acquire_vertex(){
        if(free_vertices.empty()) return next_vertex++;
        const int vertex = free_vertices.back();
        free_vertices.pop_back();
        return vertex;
    }

    void release_vertex(int vertex){
        if(vertex >= 0) free_vertices.push_back(vertex);
    }

    void insert_gap(int top, int bottom){
        if(top < bottom) bands.try_emplace(top, bottom, width);
    }

    void erase_band(Bands::iterator band){
        for(const auto& [col, cut]: band->second.cuts) release_vertex(cut.vertex);
        bands.erase(band);
    }

    Bands::iterator make_explicit(int row){
        auto band = std::prev(bands.upper_bound(row));
        if(band->second.nearby_obstacles > 0) return band;
        const int top = band->first;
        const int bottom = band->second.bottom;
        erase_band(band);
        insert_gap(top, row);
        insert_gap(row + 1, bottom);
        return bands.try_emplace(row, row + 1, width).first;
    }

    void merge_into_gap(Bands::iterator band){
        int top = band->first;
        int bottom = band->second.bottom;
        if(band != bands.begin()){
            auto above = std::prev(band);
            if(above->second.nearby_obstacles == 0){
                top = above->first;
                erase_band(above);
            }
        }
        auto below = std::next(band);
        if(below != bands.end() && below->second.nearby_obstacles == 0){
            bottom = below->second.bottom;
            erase_band(below);
        }
        erase_band(band);
        insert_gap(top, bottom);
    }

    void change_cut(Band& band, int col, bool blocked){
        if(col == 0 || col == width) return;
        if(blocked){
            ++band.cuts[col].references;
            return;
        }
        auto cut = band.cuts.find(col);
        if(--cut->second.references == 0){
            release_vertex(cut->second.vertex);
            band.cuts.erase(cut);
        }
    }

    std::vector<Position> affected_positions(int row, int col) const{
        std::vector<Position> result;
        // Adjacent gaps can merge with a row that becomes obstacle-free.
        const int last = row + std::min(2, height - 1 - row);
        for(int y = std::max(0, row - 2); y <= last; ++y){
            const auto band = std::prev(bands.upper_bound(y));
            const auto& cuts = band->second.cuts;
            auto cut = cuts.lower_bound(col);
            if(cut != cuts.begin()) --cut;
            for(; cut->first < width && cut->first <= col + 1; ++cut){
                result.emplace_back(band->first, cut->first);
            }
        }
        std::sort(result.begin(), result.end());
        result.erase(std::unique(result.begin(), result.end()), result.end());
        return result;
    }

    int vertical_neighbor(Bands::const_iterator band, Bands::const_iterator other, int col) const{
        if(col > 0){
            if(band->second.nearby_obstacles == 0 || other->second.nearby_obstacles == 0 ||
               (!obstacles.contains({band->first, col - 1}) &&
                !obstacles.contains({other->first, col - 1}))) return -1;
        }
        const auto& cuts = other->second.cuts;
        const auto cut = cuts.find(col);
        return cut == cuts.end() ? -1 : cut->second.vertex;
    }

    std::vector<Edge> incident_edges(const std::vector<Position>& positions) const{
        std::vector<Edge> edges;
        for(const auto& [top, col]: positions){
            const auto band = bands.find(top);
            const auto& cuts = band->second.cuts;
            const auto cut = cuts.find(col);
            const int vertex = cut->second.vertex;
            if(vertex < 0) continue;
            auto append = [&](int neighbor){
                if(neighbor >= 0){
                    edges.emplace_back(std::min(vertex, neighbor), std::max(vertex, neighbor));
                }
            };
            if(cut != cuts.begin()) append(std::prev(cut)->second.vertex);
            append(std::next(cut)->second.vertex);
            if(band != bands.begin()) append(vertical_neighbor(band, std::prev(band), col));
            const auto below = std::next(band);
            if(below != bands.end()) append(vertical_neighbor(band, below, col));
        }
        std::sort(edges.begin(), edges.end());
        edges.erase(std::unique(edges.begin(), edges.end()), edges.end());
        return edges;
    }

    void refresh_vertex(int top, int col){
        auto& band = bands.find(top)->second;
        auto cut = band.cuts.find(col);
        int& vertex = cut->second.vertex;
        if(obstacles.contains({top, col})){
            release_vertex(vertex);
            vertex = -1;
            return;
        }
        if(vertex < 0) vertex = acquire_vertex();
        const long long area = static_cast<long long>(band.bottom - top) *
                               (std::next(cut)->first - col);
        graph.set_vertex_weight(vertex, area);
    }

    bool change_obstacle(int row, int col, bool blocked){
        if(!in_bounds(row, col))[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (grid obstacle).");
        }
        const Position obstacle{row, col};
        const auto existing = obstacles.find(obstacle);
        if((existing != obstacles.end()) == blocked) return false;
        if(blocked && obstacles.size() == static_cast<std::size_t>(max_obstacles))[[unlikely]]{
            throw std::runtime_error("library assertion fault: grid obstacle capacity exceeded.");
        }
        const auto old_edges = incident_edges(affected_positions(row, col));
        if(blocked) obstacles.insert(obstacle);
        else obstacles.erase(existing);

        const int last = row + std::min(1, height - 1 - row);
        for(int y = std::max(0, row - 1); y <= last; ++y){
            auto band = blocked ? make_explicit(y) : bands.find(y);
            auto& data = band->second;
            data.nearby_obstacles += blocked ? 1 : -1;
            change_cut(data, col, blocked);
            change_cut(data, col + 1, blocked);
            if(data.nearby_obstacles == 0) merge_into_gap(band);
        }

        const auto positions = affected_positions(row, col);
        for(const auto& [top, left]: positions) refresh_vertex(top, left);
        // Recycled vertex IDs use their new weights. Only changed pairs need to reach HDLT.
        const auto new_edges = incident_edges(positions);
        for(const auto& edge: old_edges){
            if(!std::binary_search(new_edges.begin(), new_edges.end(), edge)){
                graph.erase_edge(edge.first, edge.second);
            }
        }
        for(const auto& edge: new_edges){
            if(!std::binary_search(old_edges.begin(), old_edges.end(), edge)){
                graph.add_edge(edge.first, edge.second);
            }
        }
        return true;
    }

public:
    OnlineSparseGridConnectedComponents(
        int height, int width, int max_obstacles,
        const std::vector<std::pair<int, int>>& obstacles = {}
    ): height(height), width(width), max_obstacles(max_obstacles),
       graph(vertex_capacity(max_obstacles), true){
        if(height <= 0 || width <= 0)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (grid dimensions).");
        }
        insert_gap(0, height);
        refresh_vertex(0, 0);
        for(const auto& [row, col]: obstacles) add_obstacle(row, col);
    }

    bool add_obstacle(int row, int col){ return change_obstacle(row, col, true); }
    bool erase_obstacle(int row, int col){ return change_obstacle(row, col, false); }

    long long component_size_at(int row, int col) const{
        if(!in_bounds(row, col)) return 0;
        const auto& band = std::prev(bands.upper_bound(row))->second;
        const int vertex = std::prev(band.cuts.upper_bound(col))->second.vertex;
        return vertex < 0 ? 0 : graph.component_sum(vertex);
    }
};

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_COMPONENTS_ONLINE_SPARSE_GRID_CONNECTED_COMPONENTS_HPP_INCLUDED
