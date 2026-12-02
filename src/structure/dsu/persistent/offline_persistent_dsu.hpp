#ifndef CPPLIB_SRC_STRUCTURE_DSU_PERSISTENT_OFFLINE_PERSISTENT_DSU_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_DSU_PERSISTENT_OFFLINE_PERSISTENT_DSU_HPP_INCLUDED

#include <cstddef>
#include <memory>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../../array/rollback_array.hpp"

template<int MAX_SIZE = -1, int MAX_VERSION = -1, int MAX_QUERY = MAX_VERSION>
class OfflinePersistentDSU{
    static_assert(MAX_SIZE == -1 || MAX_SIZE > 0);
    static_assert(MAX_VERSION >= -1);
    static_assert(MAX_QUERY >= -1);
    static_assert(MAX_VERSION <= std::numeric_limits<int>::max() / 2);
    static_assert(MAX_QUERY < std::numeric_limits<int>::max());

    static int checked_size(int size){
        if(size < 0 || (MAX_SIZE >= 0 && MAX_SIZE < size))[[unlikely]]{
            throw std::out_of_range("OfflinePersistentDSU size is out of range");
        }
        return size;
    }

    struct Version{
        int left = -1;
        int right = -1;
        int first_child = -1;
        int next_sibling = -1;
        int first_query = -1;
    };
    struct Query{
        int left;
        int right;
        int next;
    };
    using History = RollbackArray<int, MAX_SIZE, (MAX_VERSION < 0 ? -1 : 2 * MAX_VERSION)>;
    struct State{
        History parent_or_size;

        explicit State(int size): parent_or_size(size, -1){}
    };
    struct Frame{
        int next_child;
        typename History::Snapshot snapshot;
    };

    int size_ = 0;
    std::unique_ptr<State> state_;
    std::vector<Version> versions_{Version{}};
    std::vector<Query> queries_;

    void check_vertex(int vertex, const char* operation) const{
        if(vertex < 0 || size_ <= vertex)[[unlikely]]{
            throw std::out_of_range(operation);
        }
    }
    void check_version(int version, const char* operation) const{
        if(version < 0 || versions() <= version)[[unlikely]]{
            throw std::out_of_range(operation);
        }
    }
    int leader_unchecked(int vertex) const{
        while(true){
            const int parent = state_->parent_or_size.get(vertex);
            if(parent < 0) return vertex;
            vertex = parent;
        }
    }
    void merge_unchecked(int left, int right){
        left = leader_unchecked(left);
        right = leader_unchecked(right);
        if(left == right) return;
        if(state_->parent_or_size.get(left) >
           state_->parent_or_size.get(right)){
            std::swap(left, right);
        }
        state_->parent_or_size.set(
            left,
            state_->parent_or_size.get(left) +
                state_->parent_or_size.get(right)
        );
        state_->parent_or_size.set(right, left);
    }
    int append_version(int parent, int left, int right){
        check_version(parent, "OfflinePersistentDSU version is out of range");
        const int created = versions();
        if(created == std::numeric_limits<int>::max() || (MAX_VERSION >= 0 && created > MAX_VERSION))[[unlikely]]{
            throw std::length_error("OfflinePersistentDSU version capacity exceeded");
        }
        versions_.push_back({left, right, -1, versions_[parent].first_child, -1});
        versions_[parent].first_child = created;
        return created;
    }

public:
    explicit OfflinePersistentDSU(int size = (MAX_SIZE < 0 ? 0 : MAX_SIZE)):
        size_(checked_size(size)),
        state_(std::make_unique<State>(size_)){
        if constexpr(MAX_VERSION >= 0) versions_.reserve(static_cast<std::size_t>(MAX_VERSION) + 1);
    }

    OfflinePersistentDSU(const OfflinePersistentDSU&) = delete;
    OfflinePersistentDSU& operator=(const OfflinePersistentDSU&) = delete;
    OfflinePersistentDSU(OfflinePersistentDSU&&) noexcept = default;
    OfflinePersistentDSU& operator=(OfflinePersistentDSU&&) noexcept = default;

    int size() const noexcept{ return size_; }
    int versions() const noexcept{ return static_cast<int>(versions_.size()); }
    int query_count() const noexcept{ return static_cast<int>(queries_.size()); }

    int merge(int version, int left, int right){
        check_vertex(left, "OfflinePersistentDSU merge vertex is out of range");
        check_vertex(right, "OfflinePersistentDSU merge vertex is out of range");
        return append_version(version, left, right);
    }

    int fork(int version){
        return append_version(version, -1, -1);
    }

    int query_same(int version, int left, int right){
        check_version(version, "OfflinePersistentDSU query version is out of range");
        check_vertex(left, "OfflinePersistentDSU query vertex is out of range");
        check_vertex(right, "OfflinePersistentDSU query vertex is out of range");
        const int index = query_count();
        if(index == std::numeric_limits<int>::max() || index == MAX_QUERY)[[unlikely]]{
            throw std::length_error("OfflinePersistentDSU query capacity exceeded");
        }
        queries_.push_back({left, right, versions_[version].first_query});
        versions_[version].first_query = index;
        return index;
    }

    std::vector<int> solve(){
        std::vector<int> answer(queries_.size());
        std::vector<Frame> stack;
        stack.reserve(versions_.size());
        const auto enter = [&](int version, typename History::Snapshot snapshot){
            const Version& node = versions_[version];
            for(int index = node.first_query; index != -1; index = queries_[index].next){
                const Query& query = queries_[index];
                answer[index] = leader_unchecked(query.left) == leader_unchecked(query.right);
            }
            stack.push_back({node.first_child, snapshot});
        };
        const auto initial = state_->parent_or_size.snapshot();
        try{
            enter(0, initial);
            while(!stack.empty()){
                Frame& frame = stack.back();
                if(frame.next_child == -1){
                    state_->parent_or_size.rollback(frame.snapshot);
                    stack.pop_back();
                    continue;
                }
                const int child = frame.next_child;
                const Version& node = versions_[child];
                frame.next_child = node.next_sibling;
                const auto snapshot = state_->parent_or_size.snapshot();
                if(node.left != -1) merge_unchecked(node.left, node.right);
                enter(child, snapshot);
            }
        }catch(...){
            state_->parent_or_size.rollback(initial);
            throw;
        }
        return answer;
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_DSU_PERSISTENT_OFFLINE_PERSISTENT_DSU_HPP_INCLUDED
