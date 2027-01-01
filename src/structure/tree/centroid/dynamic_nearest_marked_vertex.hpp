#ifndef CPPLIB_SRC_STRUCTURE_TREE_CENTROID_DYNAMIC_NEAREST_MARKED_VERTEX_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_TREE_CENTROID_DYNAMIC_NEAREST_MARKED_VERTEX_HPP_INCLUDED

#include <array>
#include "../../array/static_or_vector.hpp"
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <vector>

#include "centroid_distance_index.hpp"

template<class Distance, int MAX_SIZE = -1>
struct DynamicNearestMarkedVertex{
    static_assert(MAX_SIZE == -1 || MAX_SIZE > 0);
    static_assert(!std::is_same_v<std::remove_cv_t<Distance>, bool>);

private:
    // Every (vertex, centroid) pair has a stable position slot. Moving an
    // item updates its slot so deletion needs no search, even for equal keys.
    struct DistanceHeap{
        struct Item{
            Distance distance;
            int* position;
        };
        Item* heap = nullptr; // Non-owning slice of State::items.
        int size = 0;

        void place(int i, Item item){
            heap[i] = item;
            *item.position = i;
        }

        void sift_up(int i, Item item){
            while(i > 0){
                const int parent = (i - 1) / 2;
                if(heap[parent].distance <= item.distance) break;
                place(i, heap[parent]);
                i = parent;
            }
            place(i, item);
        }

        void insert(Distance distance, int& position){
            sift_up(size, {distance, &position});
            ++size;
        }

        void erase(int i){
            --size;
            if(i == size) return;
            const Item last = heap[size];
            if(i > 0 && last.distance < heap[(i - 1) / 2].distance){
                sift_up(i, last);
                return;
            }
            while(i < size / 2){
                int child = 2 * i + 1;
                if(child + 1 < size && heap[child + 1].distance < heap[child].distance){
                    ++child;
                }
                if(last.distance <= heap[child].distance) break;
                place(i, heap[child]);
                i = child;
            }
            place(i, last);
        }
    };

    struct State{
        CentroidDistanceIndex<Distance, MAX_SIZE> index;
        cpplib_detail::StaticOrVector<DistanceHeap, (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE))> centroid_distances;
        cpplib_detail::StaticOrVector<unsigned char, (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE))> marked{};
        std::vector<std::size_t> offsets;
        std::unique_ptr<int[]> positions;
        std::unique_ptr<typename DistanceHeap::Item[]> items;
        bool built = false;
        int marked_count = 0;

        explicit State(int n): index(n){
            centroid_distances.resize(static_cast<std::size_t>(n));
            marked.resize(static_cast<std::size_t>(n));
        }
    };

    int _n;
    std::unique_ptr<State> state;

    void check_vertex(int vertex, const char* message) const{
        if(vertex < 0 || _n <= vertex)[[unlikely]]{
            throw std::runtime_error(message);
        }
    }

    void check_built(const char* message) const{
        if(!state->built)[[unlikely]]{
            throw std::runtime_error(message);
        }
    }

    static Distance checked_add(const Distance& left, const Distance& right){
        if constexpr(std::is_integral_v<Distance>){
            constexpr Distance maximum = std::numeric_limits<Distance>::max();
            if constexpr(std::is_unsigned_v<Distance>){
                if(left > maximum - right)[[unlikely]]{
                    throw std::overflow_error(
                        "library assertion fault: distance overflow (nearest_distance)."
                    );
                }
            }else{
                constexpr Distance minimum = std::numeric_limits<Distance>::min();
                if((right > 0 && left > maximum - right)
                    || (right < 0 && left < minimum - right))[[unlikely]]{
                    throw std::overflow_error(
                        "library assertion fault: distance overflow (nearest_distance)."
                    );
                }
            }
        }
        return left + right;
    }

    void set_marked_unchecked(int vertex, bool value){
        if(state->marked[vertex] == value){
            return;
        }
        auto slot = state->offsets[vertex];
        for(const auto& entry: state->index.entries(vertex)){
            auto& distances = state->centroid_distances[entry.centroid];
            if(value) distances.insert(entry.distance, state->positions[slot]);
            else distances.erase(state->positions[slot]);
            ++slot;
        }
        state->marked[vertex] = value;
        state->marked_count += value ? 1 : -1;
    }

public:
    explicit DynamicNearestMarkedVertex(int n = (MAX_SIZE < 0 ? 0 : MAX_SIZE)): _n(n), state(nullptr){
        if(n < 0 || (MAX_SIZE >= 0 && MAX_SIZE < n))[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: range violation (constructor)."
            );
        }
        state = std::make_unique<State>(n);
    }

    int size() const{
        return _n;
    }

    void add_edge(int left, int right, const Distance& weight){
        if(weight < Distance{})[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: negative edge weight (add_edge)."
            );
        }
        state->index.add_edge(left, right, weight);
    }

    void build(bool initially_marked = false){
        // The index rejects new edges after build, so later calls only
        // need to reset the marked set.
        if(!state->built){
            state->index.build();
            std::vector<int> counts(_n);
            state->offsets.resize(_n);
            std::size_t total = 0;
            for(int vertex = 0; vertex < _n; ++vertex){
                state->offsets[vertex] = total;
                const auto entries = state->index.entries(vertex);
                total += entries.size();
                for(const auto& entry: entries) ++counts[entry.centroid];
            }
            // One heap item and one reverse index per entry. Neither array
            // moves during updates, so the pointers in heaps remain valid.
            state->positions = std::make_unique_for_overwrite<int[]>(total);
            state->items = std::make_unique_for_overwrite<typename DistanceHeap::Item[]>(total);
            auto* next = state->items.get();
            for(int vertex = 0; vertex < _n; ++vertex){
                state->centroid_distances[vertex].heap = next;
                next += counts[vertex];
            }
        }
        for(int vertex = 0; vertex < _n; ++vertex){
            state->centroid_distances[vertex].size = 0;
            state->marked[vertex] = false;
        }
        state->marked_count = 0;
        state->built = true;
        if(initially_marked){
            for(int vertex = 0; vertex < _n; ++vertex){
                set_marked_unchecked(vertex, true);
            }
        }
    }

    int marked_count() const{
        check_built("library assertion fault: build is required (marked_count).");
        return state->marked_count;
    }

    bool is_marked(int vertex) const{
        check_built("library assertion fault: build is required (is_marked).");
        check_vertex(vertex, "library assertion fault: range violation (is_marked).");
        return state->marked[vertex];
    }

    void set_marked(int vertex, bool value){
        check_built("library assertion fault: build is required (set_marked).");
        check_vertex(vertex, "library assertion fault: range violation (set_marked).");
        set_marked_unchecked(vertex, value);
    }

    void mark(int vertex){
        set_marked(vertex, true);
    }

    void unmark(int vertex){
        set_marked(vertex, false);
    }

    void toggle(int vertex){
        check_built("library assertion fault: build is required (toggle).");
        check_vertex(vertex, "library assertion fault: range violation (toggle).");
        set_marked_unchecked(vertex, !state->marked[vertex]);
    }

    std::optional<Distance> nearest_distance(int vertex) const{
        check_built("library assertion fault: build is required (nearest_distance).");
        check_vertex(
            vertex,
            "library assertion fault: range violation (nearest_distance)."
        );
        if(state->marked_count == 0){
            return std::nullopt;
        }

        std::optional<Distance> answer;
        for(const auto& entry: state->index.entries(vertex)){
            const auto& distances = state->centroid_distances[entry.centroid];
            if(distances.size == 0){
                continue;
            }
            Distance candidate = checked_add(entry.distance, distances.heap[0].distance);
            if(!answer || candidate < *answer){
                answer = candidate;
            }
        }
        return answer;
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_TREE_CENTROID_DYNAMIC_NEAREST_MARKED_VERTEX_HPP_INCLUDED
