#ifndef CPPLIB_SRC_STRUCTURE_ARRAY_PERSISTENT_ARRAY_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_ARRAY_PERSISTENT_ARRAY_HPP_INCLUDED

#include <array>
#include <bit>
#include <cstddef>
#include <limits>
#include <optional>
#include <stdexcept>
#include <vector>

#include "static_or_vector.hpp"

template<class T, int MAX_SIZE = -1, int MAX_VERSION = -1>
struct PersistentArray{
    static_assert(MAX_SIZE == -1 || MAX_SIZE > 0);
    static_assert(MAX_VERSION >= -1);
    static_assert(MAX_VERSION < std::numeric_limits<int>::max());

private:
    static constexpr int height = []{
        std::size_t width = 1;
        int h = 0;
        while(width < static_cast<std::size_t>(MAX_SIZE < 0 ? 0 : MAX_SIZE)){
            width <<= 1;
            h++;
        }
        return h;
    }();

    static constexpr std::size_t nodes_per_update =
        static_cast<std::size_t>(height) + 1;

    static_assert(
        MAX_VERSION < 0 || static_cast<std::size_t>(MAX_VERSION) <=
        std::numeric_limits<std::size_t>::max() / nodes_per_update
    );

    static constexpr std::size_t node_capacity =
        static_cast<std::size_t>(MAX_VERSION) * nodes_per_update;

    static_assert(
        MAX_SIZE < 0 || MAX_VERSION < 0 || node_capacity <= static_cast<std::size_t>(std::numeric_limits<int>::max())
    );

    struct Node{
        int left;
        int right;
    };

    int _n = 0;
    int version_count = 1;
    int node_count = 0;
    int value_count = 0;

    cpplib_detail::StaticOrVector<std::optional<T>, MAX_SIZE> initial;
    cpplib_detail::StaticOrVector<int, (MAX_VERSION < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_VERSION) + 1)> root;
    cpplib_detail::StaticOrVector<Node, (MAX_SIZE < 0 || MAX_VERSION < 0 ? -1 : static_cast<std::ptrdiff_t>(node_capacity))> nodes;
    cpplib_detail::StaticOrVector<std::optional<T>, MAX_VERSION> updated_values;

    void initialize(int n){
        if(n < 0 || (MAX_SIZE >= 0 && MAX_SIZE < n))[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: range violation (constructor)."
            );
        }

        _n = n;
        initial.resize(static_cast<std::size_t>(n));
        root.ensure(1);
        root.fill(-1);
    }

    void check_version(int version, const char* message) const{
        if(version < 0 || version_count <= version)[[unlikely]]{
            throw std::runtime_error(message);
        }
    }

    void prepare_path(int width, int position){
        // Fixed storage includes one maximum-depth path for every available update.
        if constexpr(MAX_SIZE < 0 || MAX_VERSION < 0){
            const auto available = static_cast<std::size_t>(std::numeric_limits<int>::max() - node_count);
            std::size_t length = std::bit_width(static_cast<unsigned>(width - 1)) + 1;
            if(length > available)[[unlikely]]{
                // For a non-power-of-two length, some leaves are one level shallower.
                length = 1;
                int left = 0, right = width;
                while(right - left > 1){
                    const int middle = left + (right - left) / 2;
                    if(position < middle) right = middle;
                    else left = middle;
                    ++length;
                }
                if(length > available){
                    throw std::runtime_error(
                        "library assertion fault: node capacity exceeded (set)."
                    );
                }
            }
            nodes.ensure(static_cast<std::size_t>(node_count) + length);
        }
    }

    int copy_path(int source, int width, int position, int value_index){
        const int new_root = node_count;
        int left = 0, right = width, current = new_root;
        while(right - left > 1){
            Node copy = source == -1 ? Node{-1, -1} : nodes[source];
            const int middle = left + (right - left) / 2;
            if(position < middle){
                source = copy.left;
                copy.left = current + 1;
                right = middle;
            }else{
                source = copy.right;
                copy.right = current + 1;
                left = middle;
            }
            nodes[current++] = copy;
        }
        nodes[current] = {value_index, -1};
        node_count = current + 1;
        return new_root;
    }

public:
    PersistentArray(const PersistentArray&) = delete;
    PersistentArray& operator=(const PersistentArray&) = delete;
    PersistentArray(PersistentArray&&) = delete;
    PersistentArray& operator=(PersistentArray&&) = delete;

    explicit PersistentArray(int n = (MAX_SIZE < 0 ? 0 : MAX_SIZE)){
        initialize(n);
        for(int i = 0; i < _n; i++){
            initial[i].emplace();
        }
    }

    PersistentArray(int n, const T& value){
        initialize(n);
        for(int i = 0; i < _n; i++){
            initial[i].emplace(value);
        }
    }

    explicit PersistentArray(const std::vector<T>& v){
        if(MAX_SIZE >= 0 && v.size() > static_cast<std::size_t>(MAX_SIZE))[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: range violation (constructor)."
            );
        }

        initialize(cpplib_detail::checked_int_size(v.size()));
        for(int i = 0; i < _n; i++){
            initial[i].emplace(v[static_cast<std::size_t>(i)]);
        }
    }

    template<std::size_t N>
    explicit PersistentArray(const std::array<T, N>& v){
        if(MAX_SIZE >= 0 && N > static_cast<std::size_t>(MAX_SIZE))[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: range violation (constructor)."
            );
        }

        initialize(cpplib_detail::checked_int_size(N));
        for(int i = 0; i < _n; i++){
            initial[i].emplace(v[static_cast<std::size_t>(i)]);
        }
    }

    int size() const{
        return _n;
    }

    int versions() const{
        return version_count;
    }

    int latest_version() const{
        return version_count - 1;
    }

    const T& get(int version, int k) const{
        check_version(
            version,
            "library assertion fault: range violation (get)."
        );
        if(k < 0 || _n <= k)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: range violation (get)."
            );
        }

        int current = root[version];
        int l = 0;
        int r = MAX_SIZE < 0 ? _n : MAX_SIZE;

        while(current != -1 && r - l > 1){
            int mid = l + (r - l) / 2;
            if(k < mid){
                current = nodes[current].left;
                r = mid;
            }else{
                current = nodes[current].right;
                l = mid;
            }
        }

        if(current != -1){
            int value_index = nodes[current].left;
            if(value_index != -1){
                return *updated_values[value_index];
            }
        }
        return *initial[k];
    }

    int set(int version, int k, const T& x){
        check_version(
            version,
            "library assertion fault: range violation (set)."
        );
        if(k < 0 || _n <= k)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: range violation (set)."
            );
        }
        if(version_count == std::numeric_limits<int>::max() || (MAX_VERSION >= 0 && version_count > MAX_VERSION))[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: version capacity exceeded (set)."
            );
        }

        int new_value_index = value_count;
        std::optional<T> copied;
        if constexpr(MAX_VERSION < 0) copied.emplace(x);
        root.ensure(static_cast<std::size_t>(version_count) + 1);
        const int width = MAX_SIZE < 0 ? _n : MAX_SIZE;
        prepare_path(width, k);
        updated_values.ensure(static_cast<std::size_t>(new_value_index) + 1);
        updated_values[new_value_index].emplace(copied ? *copied : x);
        value_count++;

        const int new_root = copy_path(root[version], width, k, new_value_index);
        int new_version = version_count++;
        root[new_version] = new_root;
        return new_version;
    }

    int fork(int version){
        check_version(
            version,
            "library assertion fault: range violation (fork)."
        );
        if(version_count == std::numeric_limits<int>::max() || (MAX_VERSION >= 0 && version_count > MAX_VERSION))[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: version capacity exceeded (fork)."
            );
        }

        root.ensure(static_cast<std::size_t>(version_count) + 1);
        int new_version = version_count++;
        root[new_version] = root[version];
        return new_version;
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_ARRAY_PERSISTENT_ARRAY_HPP_INCLUDED
