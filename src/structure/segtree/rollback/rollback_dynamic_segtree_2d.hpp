#ifndef CPPLIB_SRC_STRUCTURE_SEGTREE_ROLLBACK_ROLLBACK_DYNAMIC_SEGTREE_2D_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_SEGTREE_ROLLBACK_ROLLBACK_DYNAMIC_SEGTREE_2D_HPP_INCLUDED
#include <limits>
#include "../../array/static_or_vector.hpp"
#include "../detail/dynamic_segtree_traversal.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <type_traits>

template<auto Monoid, long long MAX_HEIGHT = -1, long long MAX_WIDTH = -1,
         int MAX_ROW_NODES = -1, int MAX_COLUMN_NODES = -1, int MAX_CHANGES = -1>
struct RollbackDynamicSegtree2D{
    static_assert(0 < MAX_HEIGHT && MAX_HEIGHT < 0x3fffffffffffffffLL);
    static_assert(0 < MAX_WIDTH && MAX_WIDTH < 0x3fffffffffffffffLL);
    static_assert(MAX_ROW_NODES >= 0 && MAX_COLUMN_NODES >= 0 && MAX_CHANGES >= 0);
    using S = typename std::remove_cvref_t<decltype(Monoid)>::S;
    using Snapshot = int;

private:
    using ColumnPath = cpplib_detail::DynamicSegtreeColumnPath;

    struct RowNode{
        int left = -1, right = -1, columns = -1, parent = -1;
        bool parent_right = false;
    };
    struct ColumnNode{
        int left = -1, right = -1, parent = -1, owner_row = -1;
        bool parent_right = false;
        S value;
        explicit ColumnNode(const S& value_): value(value_){}
    };
    std::array<std::optional<RowNode>, MAX_ROW_NODES> row_nodes;
    std::array<std::optional<ColumnNode>, MAX_COLUMN_NODES> column_nodes;
    std::array<int, MAX_CHANGES> changed_node{};
    std::array<std::optional<S>, MAX_CHANGES> old_value;
    std::array<int, MAX_CHANGES> operation_change{}, operation_rows{}, operation_columns{}, operation_root{};
    int root = -1, row_count = 0, column_count = 0, change_count = 0, operation_count = 0;

    int row_left(int node) const{ return node == -1 ? -1 : row_nodes[static_cast<std::size_t>(node)]->left; }
    int row_right(int node) const{ return node == -1 ? -1 : row_nodes[static_cast<std::size_t>(node)]->right; }
    int row_columns(int node) const{ return node == -1 ? -1 : row_nodes[static_cast<std::size_t>(node)]->columns; }
    int column_left(int node) const{ return node == -1 ? -1 : column_nodes[static_cast<std::size_t>(node)]->left; }
    int column_right(int node) const{ return node == -1 ? -1 : column_nodes[static_cast<std::size_t>(node)]->right; }
    S column_value(int node) const{ return node == -1 ? Monoid.e() : column_nodes[static_cast<std::size_t>(node)]->value; }

    int new_row(int parent, bool parent_right){
        const int result = row_count;
        row_nodes[static_cast<std::size_t>(result)].emplace();
        row_nodes[static_cast<std::size_t>(result)]->parent = parent;
        row_nodes[static_cast<std::size_t>(result)]->parent_right = parent_right;
        ++row_count;
        return result;
    }
    int new_column(int parent, bool parent_right, int owner_row){
        const int result = column_count;
        column_nodes[static_cast<std::size_t>(result)].emplace(Monoid.e());
        auto& node = *column_nodes[static_cast<std::size_t>(result)];
        node.parent = parent;
        node.parent_right = parent_right;
        node.owner_row = owner_row;
        ++column_count;
        return result;
    }
    void write(int node, const S& value){
        const int change = change_count;
        old_value[static_cast<std::size_t>(change)].emplace(column_nodes[static_cast<std::size_t>(node)]->value);
        changed_node[static_cast<std::size_t>(change)] = node;
        column_nodes[static_cast<std::size_t>(node)]->value = value;
        ++change_count;
    }
    int required_columns(const cpplib_detail::DynamicSegtreePath& rows, const ColumnPath& cols) const{
        int required = rows.size * cols.size;
        // 既存の列経路と共有できるノードを差し引く。
        for(int i = 0; i < rows.size - rows.missing; ++i){
            int node = row_columns(rows.nodes[i]);
            for(int j = 0; node != -1; ++j){
                --required;
                if(j + 1 == cols.size) break;
                node = cols.right[j] ? column_right(node) : column_left(node);
            }
        }
        return required;
    }
    void ensure_row_path(cpplib_detail::DynamicSegtreePath& rows){
        const int first = std::max(1, rows.size - rows.missing);
        if(root == -1){
            root = new_row(-1, false);
            rows.nodes[0] = root;
        }
        for(int i = first; i < rows.size; ++i){
            const int parent = rows.nodes[i - 1];
            const bool right = rows.right[i - 1];
            const int child = new_row(parent, right);
            rows.nodes[i] = child;
            if(right) row_nodes[parent]->right = child;
            else row_nodes[parent]->left = child;
        }
    }
    void column_set_current(int owner, const ColumnPath& cols, const S& value){
        int& owner_root = row_nodes[static_cast<std::size_t>(owner)]->columns;
        if(owner_root == -1) owner_root = new_column(-1, false, owner);
        std::array<int, 63> path;
        path[0] = owner_root;
        for(int i = 0; i + 1 < cols.size; ++i){
            const int node = path[i];
            const bool right = cols.right[i];
            auto& current = *column_nodes[node];
            int& child = right ? current.right : current.left;
            if(child == -1) child = new_column(node, right, -1);
            path[i + 1] = child;
        }
        write(path[cols.size - 1], value);
        for(int i = cols.size - 2; i >= 0; --i){
            const int node = path[i];
            write(node, Monoid.op(column_value(column_left(node)), column_value(column_right(node))));
        }
    }
    S column_get(int node, long long position) const{
        long long left = 0, right = MAX_WIDTH;
        while(node != -1 && right - left > 1){
            const long long middle = left + (right - left) / 2;
            if(position < middle){ node = column_left(node); right = middle; }
            else{ node = column_right(node); left = middle; }
        }
        return column_value(node);
    }
    void restore_changes(int snapshot){
        while(snapshot < change_count){
            const int change = --change_count;
            column_nodes[static_cast<std::size_t>(changed_node[static_cast<std::size_t>(change)])]->value =
                *old_value[static_cast<std::size_t>(change)];
            old_value[static_cast<std::size_t>(change)].reset();
        }
    }
    void reset_columns(int snapshot){
        while(snapshot < column_count){
            const int node = --column_count;
            const ColumnNode& removed = *column_nodes[static_cast<std::size_t>(node)];
            if(removed.parent != -1){
                if(removed.parent_right) column_nodes[static_cast<std::size_t>(removed.parent)]->right = -1;
                else column_nodes[static_cast<std::size_t>(removed.parent)]->left = -1;
            }else if(removed.owner_row != -1){
                row_nodes[static_cast<std::size_t>(removed.owner_row)]->columns = -1;
            }
            column_nodes[static_cast<std::size_t>(node)].reset();
        }
    }
    void reset_rows(int snapshot){
        while(snapshot < row_count){
            const int node = --row_count;
            const RowNode removed = *row_nodes[static_cast<std::size_t>(node)];
            if(removed.parent != -1){
                if(removed.parent_right) row_nodes[static_cast<std::size_t>(removed.parent)]->right = -1;
                else row_nodes[static_cast<std::size_t>(removed.parent)]->left = -1;
            }
            row_nodes[static_cast<std::size_t>(node)].reset();
        }
    }
    void undo_one(){
        const int operation = --operation_count;
        restore_changes(operation_change[static_cast<std::size_t>(operation)]);
        reset_columns(operation_columns[static_cast<std::size_t>(operation)]);
        reset_rows(operation_rows[static_cast<std::size_t>(operation)]);
        root = operation_root[static_cast<std::size_t>(operation)];
    }
    static void check_point(long long row, long long col, const char* message){
        if(row < 0 || MAX_HEIGHT <= row || col < 0 || MAX_WIDTH <= col)[[unlikely]]
            throw std::runtime_error(message);
    }
    static void check_rectangle(long long rb, long long cb, long long re, long long ce,
                                const char* message){
        if(rb < 0 || re < rb || MAX_HEIGHT < re || cb < 0 || ce < cb || MAX_WIDTH < ce)[[unlikely]]
            throw std::runtime_error(message);
    }

public:
    RollbackDynamicSegtree2D() = default;
    RollbackDynamicSegtree2D(const RollbackDynamicSegtree2D&) = delete;
    RollbackDynamicSegtree2D& operator=(const RollbackDynamicSegtree2D&) = delete;
    int history_size() const{ return operation_count; }
    int row_nodes_used() const{ return row_count; }
    int column_nodes_used() const{ return column_count; }
    int changes_used() const{ return change_count; }
    bool can_undo() const{ return operation_count != 0; }

    void set(long long row, long long col, const S& value){
        check_point(row, col, "library assertion fault: range violation (RollbackDynamicSegtree2D::set). ");
        cpplib_detail::DynamicSegtreePath rows(row_nodes, root, MAX_HEIGHT, row);
        const ColumnPath cols(MAX_WIDTH, col);
        const int rows_needed = rows.missing;
        const int columns_needed = required_columns(rows, cols);
        const int changes_needed = rows.size * cols.size;
        if(static_cast<long long>(row_count) + rows_needed > MAX_ROW_NODES)[[unlikely]]
            throw std::runtime_error("library assertion fault: row node capacity exceeded (RollbackDynamicSegtree2D::set). ");
        if(static_cast<long long>(column_count) + columns_needed > MAX_COLUMN_NODES)[[unlikely]]
            throw std::runtime_error("library assertion fault: column node capacity exceeded (RollbackDynamicSegtree2D::set). ");
        if(static_cast<long long>(change_count) + changes_needed > MAX_CHANGES || operation_count == MAX_CHANGES)[[unlikely]]
            throw std::runtime_error("library assertion fault: history capacity exceeded (RollbackDynamicSegtree2D::set). ");
        const int row_snapshot = row_count, column_snapshot = column_count;
        const int change_snapshot = change_count, root_snapshot = root;
        try{
            ensure_row_path(rows);
            S next = value;
            for(int i = rows.size - 1; i >= 0; --i){
                const int node = rows.nodes[i];
                if(i + 1 != rows.size){
                    // 更新した側の集計値は next にあるので、反対側だけを調べる。
                    const int sibling = rows.right[i] ? row_left(node) : row_right(node);
                    const S other = column_value(cols.leaf(column_nodes, row_columns(sibling)));
                    next = rows.right[i] ? Monoid.op(other, next) : Monoid.op(next, other);
                }
                column_set_current(node, cols, next);
            }
        }catch(...){
            restore_changes(change_snapshot);
            reset_columns(column_snapshot);
            reset_rows(row_snapshot);
            root = root_snapshot;
            throw;
        }
        const int operation = operation_count++;
        operation_change[static_cast<std::size_t>(operation)] = change_snapshot;
        operation_rows[static_cast<std::size_t>(operation)] = row_snapshot;
        operation_columns[static_cast<std::size_t>(operation)] = column_snapshot;
        operation_root[static_cast<std::size_t>(operation)] = root_snapshot;
    }
    void apply(long long row, long long col, const S& value){
        set(row, col, Monoid.op(get(row, col), value));
    }
    S get(long long row, long long col) const{
        check_point(row, col, "library assertion fault: range violation (RollbackDynamicSegtree2D::get). ");
        int node = root;
        long long top = 0, bottom = MAX_HEIGHT;
        while(node != -1 && bottom - top > 1){
            const long long middle = top + (bottom - top) / 2;
            if(row < middle){ node = row_left(node); bottom = middle; }
            else{ node = row_right(node); top = middle; }
        }
        return column_get(row_columns(node), col);
    }
    S prod(long long rb, long long cb, long long re, long long ce) const{
        check_rectangle(rb, cb, re, ce, "library assertion fault: range violation (RollbackDynamicSegtree2D::prod). ");
        if(rb == re || cb == ce) return Monoid.e();
        return cpplib_detail::DynamicSegtreeQuery<Monoid>::prod_2d(
            row_nodes, column_nodes, root, 0, MAX_HEIGHT, MAX_WIDTH, rb, re, cb, ce
        );
    }
    S all_prod() const{ return column_value(row_columns(root)); }
    Snapshot snapshot() const{ return operation_count; }
    void undo(){
        if(!can_undo())[[unlikely]]
            throw std::runtime_error("library assertion fault: undo history is empty (RollbackDynamicSegtree2D::undo). ");
        undo_one();
    }
    void rollback(Snapshot target){
        if(target < 0 || operation_count < target)[[unlikely]]
            throw std::runtime_error("library assertion fault: range violation (RollbackDynamicSegtree2D::rollback). ");
        while(target < operation_count) undo_one();
    }
};

// Capacity omitted: vectors grow with live nodes, versions and history.
template<auto Monoid>
struct RollbackDynamicSegtree2D<Monoid, -1, -1, -1, -1, -1> {
    long long MAX_HEIGHT = 0;
    long long MAX_WIDTH = 0;
    static constexpr int MAX_ROW_NODES = (std::numeric_limits<int>::max() - 1);
    static constexpr int MAX_COLUMN_NODES = (std::numeric_limits<int>::max() - 1);
    static constexpr int MAX_CHANGES = (std::numeric_limits<int>::max() - 1);

    void initialize_storage(long long height, long long width){
        if(height < 0 || height >= 0x3fffffffffffffffLL) throw std::length_error("segment tree shape");
        MAX_HEIGHT = height;
        if(width < 0 || width >= 0x3fffffffffffffffLL) throw std::length_error("segment tree shape");
        MAX_WIDTH = width;
    }

    using S = typename std::remove_cvref_t<decltype(Monoid)>::S;
    using Snapshot = int;

private:
    using ColumnPath = cpplib_detail::DynamicSegtreeColumnPath;

    struct RowNode{
        int left = -1, right = -1, columns = -1, parent = -1;
        bool parent_right = false;
    };
    struct ColumnNode{
        int left = -1, right = -1, parent = -1, owner_row = -1;
        bool parent_right = false;
        S value;
        explicit ColumnNode(const S& value_): value(value_){}
    };
    cpplib_detail::StaticOrVector<std::optional<RowNode>, -1> row_nodes;
    cpplib_detail::StaticOrVector<std::optional<ColumnNode>, -1> column_nodes;
    cpplib_detail::StaticOrVector<int, -1> changed_node{};
    cpplib_detail::StaticOrVector<std::optional<S>, -1> old_value;
    cpplib_detail::StaticOrVector<int, -1> operation_change{}, operation_rows{}, operation_columns{}, operation_root{};
    int root = -1, row_count = 0, column_count = 0, change_count = 0, operation_count = 0;

    int row_left(int node) const{ return node == -1 ? -1 : row_nodes[static_cast<std::size_t>(node)]->left; }
    int row_right(int node) const{ return node == -1 ? -1 : row_nodes[static_cast<std::size_t>(node)]->right; }
    int row_columns(int node) const{ return node == -1 ? -1 : row_nodes[static_cast<std::size_t>(node)]->columns; }
    int column_left(int node) const{ return node == -1 ? -1 : column_nodes[static_cast<std::size_t>(node)]->left; }
    int column_right(int node) const{ return node == -1 ? -1 : column_nodes[static_cast<std::size_t>(node)]->right; }
    S column_value(int node) const{ return node == -1 ? Monoid.e() : column_nodes[static_cast<std::size_t>(node)]->value; }

    int new_row(int parent, bool parent_right){
        const int result = row_count;
        row_nodes[static_cast<std::size_t>(result)].emplace();
        row_nodes[static_cast<std::size_t>(result)]->parent = parent;
        row_nodes[static_cast<std::size_t>(result)]->parent_right = parent_right;
        ++row_count;
        return result;
    }
    int new_column(int parent, bool parent_right, int owner_row){
        const int result = column_count;
        column_nodes[static_cast<std::size_t>(result)].emplace(Monoid.e());
        auto& node = *column_nodes[static_cast<std::size_t>(result)];
        node.parent = parent;
        node.parent_right = parent_right;
        node.owner_row = owner_row;
        ++column_count;
        return result;
    }
    void write(int node, const S& value){
        const int change = change_count;
        old_value[static_cast<std::size_t>(change)].emplace(column_nodes[static_cast<std::size_t>(node)]->value);
        changed_node[static_cast<std::size_t>(change)] = node;
        column_nodes[static_cast<std::size_t>(node)]->value = value;
        ++change_count;
    }
    int required_columns(const cpplib_detail::DynamicSegtreePath& rows, const ColumnPath& cols) const{
        int required = rows.size * cols.size;
        // 既存の列経路と共有できるノードを差し引く。
        for(int i = 0; i < rows.size - rows.missing; ++i){
            int node = row_columns(rows.nodes[i]);
            for(int j = 0; node != -1; ++j){
                --required;
                if(j + 1 == cols.size) break;
                node = cols.right[j] ? column_right(node) : column_left(node);
            }
        }
        return required;
    }
    void ensure_row_path(cpplib_detail::DynamicSegtreePath& rows){
        const int first = std::max(1, rows.size - rows.missing);
        if(root == -1){
            root = new_row(-1, false);
            rows.nodes[0] = root;
        }
        for(int i = first; i < rows.size; ++i){
            const int parent = rows.nodes[i - 1];
            const bool right = rows.right[i - 1];
            const int child = new_row(parent, right);
            rows.nodes[i] = child;
            if(right) row_nodes[parent]->right = child;
            else row_nodes[parent]->left = child;
        }
    }
    void column_set_current(int owner, const ColumnPath& cols, const S& value){
        int& owner_root = row_nodes[static_cast<std::size_t>(owner)]->columns;
        if(owner_root == -1) owner_root = new_column(-1, false, owner);
        std::array<int, 63> path;
        path[0] = owner_root;
        for(int i = 0; i + 1 < cols.size; ++i){
            const int node = path[i];
            const bool right = cols.right[i];
            auto& current = *column_nodes[node];
            int& child = right ? current.right : current.left;
            if(child == -1) child = new_column(node, right, -1);
            path[i + 1] = child;
        }
        write(path[cols.size - 1], value);
        for(int i = cols.size - 2; i >= 0; --i){
            const int node = path[i];
            write(node, Monoid.op(column_value(column_left(node)), column_value(column_right(node))));
        }
    }
    S column_get(int node, long long position) const{
        long long left = 0, right = MAX_WIDTH;
        while(node != -1 && right - left > 1){
            const long long middle = left + (right - left) / 2;
            if(position < middle){ node = column_left(node); right = middle; }
            else{ node = column_right(node); left = middle; }
        }
        return column_value(node);
    }
    void restore_changes(int snapshot){
        while(snapshot < change_count){
            const int change = --change_count;
            column_nodes[static_cast<std::size_t>(changed_node[static_cast<std::size_t>(change)])]->value =
                *old_value[static_cast<std::size_t>(change)];
            old_value[static_cast<std::size_t>(change)].reset();
        }
    }
    void reset_columns(int snapshot){
        while(snapshot < column_count){
            const int node = --column_count;
            const ColumnNode& removed = *column_nodes[static_cast<std::size_t>(node)];
            if(removed.parent != -1){
                if(removed.parent_right) column_nodes[static_cast<std::size_t>(removed.parent)]->right = -1;
                else column_nodes[static_cast<std::size_t>(removed.parent)]->left = -1;
            }else if(removed.owner_row != -1){
                row_nodes[static_cast<std::size_t>(removed.owner_row)]->columns = -1;
            }
            column_nodes[static_cast<std::size_t>(node)].reset();
        }
    }
    void reset_rows(int snapshot){
        while(snapshot < row_count){
            const int node = --row_count;
            const RowNode removed = *row_nodes[static_cast<std::size_t>(node)];
            if(removed.parent != -1){
                if(removed.parent_right) row_nodes[static_cast<std::size_t>(removed.parent)]->right = -1;
                else row_nodes[static_cast<std::size_t>(removed.parent)]->left = -1;
            }
            row_nodes[static_cast<std::size_t>(node)].reset();
        }
    }
    void undo_one(){
        const int operation = --operation_count;
        restore_changes(operation_change[static_cast<std::size_t>(operation)]);
        reset_columns(operation_columns[static_cast<std::size_t>(operation)]);
        reset_rows(operation_rows[static_cast<std::size_t>(operation)]);
        root = operation_root[static_cast<std::size_t>(operation)];
    }
    void check_point(long long row, long long col, const char* message) const{
        if(row < 0 || MAX_HEIGHT <= row || col < 0 || MAX_WIDTH <= col)[[unlikely]]
            throw std::runtime_error(message);
    }
    void check_rectangle(long long rb, long long cb, long long re, long long ce,
                                const char* message) const{
        if(rb < 0 || re < rb || MAX_HEIGHT < re || cb < 0 || ce < cb || MAX_WIDTH < ce)[[unlikely]]
            throw std::runtime_error(message);
    }

public:
    explicit RollbackDynamicSegtree2D(long long height = 0, long long width = 0){ initialize_storage(height, width); }
    RollbackDynamicSegtree2D(const RollbackDynamicSegtree2D&) = delete;
    RollbackDynamicSegtree2D& operator=(const RollbackDynamicSegtree2D&) = delete;
    int history_size() const{ return operation_count; }
    int row_nodes_used() const{ return row_count; }
    int column_nodes_used() const{ return column_count; }
    int changes_used() const{ return change_count; }
    bool can_undo() const{ return operation_count != 0; }

    void set(long long row, long long col, const S& value){
        operation_change.ensure(static_cast<std::size_t>(operation_count) + 1);
        operation_rows.ensure(static_cast<std::size_t>(operation_count) + 1);
        operation_columns.ensure(static_cast<std::size_t>(operation_count) + 1);
        operation_root.ensure(static_cast<std::size_t>(operation_count) + 1);
        check_point(row, col, "library assertion fault: range violation (RollbackDynamicSegtree2D::set). ");
        cpplib_detail::DynamicSegtreePath rows(row_nodes, root, MAX_HEIGHT, row);
        const ColumnPath cols(MAX_WIDTH, col);
        const int rows_needed = rows.missing;
        const int columns_needed = required_columns(rows, cols);
        const int changes_needed = rows.size * cols.size;
        if(static_cast<long long>(row_count) + rows_needed > MAX_ROW_NODES)[[unlikely]]
            throw std::runtime_error("library assertion fault: row node capacity exceeded (RollbackDynamicSegtree2D::set). ");
        if(static_cast<long long>(column_count) + columns_needed > MAX_COLUMN_NODES)[[unlikely]]
            throw std::runtime_error("library assertion fault: column node capacity exceeded (RollbackDynamicSegtree2D::set). ");
        if(static_cast<long long>(change_count) + changes_needed > MAX_CHANGES || operation_count == MAX_CHANGES)[[unlikely]]
            throw std::runtime_error("library assertion fault: history capacity exceeded (RollbackDynamicSegtree2D::set). ");
        cpplib_detail::ensure_dynamic_segtree_storage(row_nodes, static_cast<std::size_t>(row_count) + rows_needed);
        cpplib_detail::ensure_dynamic_segtree_storage(column_nodes, static_cast<std::size_t>(column_count) + columns_needed);
        cpplib_detail::ensure_dynamic_segtree_storage(changed_node, static_cast<std::size_t>(change_count) + changes_needed);
        cpplib_detail::ensure_dynamic_segtree_storage(old_value, static_cast<std::size_t>(change_count) + changes_needed);
        const int row_snapshot = row_count, column_snapshot = column_count;
        const int change_snapshot = change_count, root_snapshot = root;
        try{
            ensure_row_path(rows);
            S next = value;
            for(int i = rows.size - 1; i >= 0; --i){
                const int node = rows.nodes[i];
                if(i + 1 != rows.size){
                    // 更新した側の集計値は next にあるので、反対側だけを調べる。
                    const int sibling = rows.right[i] ? row_left(node) : row_right(node);
                    const S other = column_value(cols.leaf(column_nodes, row_columns(sibling)));
                    next = rows.right[i] ? Monoid.op(other, next) : Monoid.op(next, other);
                }
                column_set_current(node, cols, next);
            }
        }catch(...){
            restore_changes(change_snapshot);
            reset_columns(column_snapshot);
            reset_rows(row_snapshot);
            root = root_snapshot;
            throw;
        }
        const int operation = operation_count++;
        operation_change[static_cast<std::size_t>(operation)] = change_snapshot;
        operation_rows[static_cast<std::size_t>(operation)] = row_snapshot;
        operation_columns[static_cast<std::size_t>(operation)] = column_snapshot;
        operation_root[static_cast<std::size_t>(operation)] = root_snapshot;
    }
    void apply(long long row, long long col, const S& value){
        set(row, col, Monoid.op(get(row, col), value));
    }
    S get(long long row, long long col) const{
        check_point(row, col, "library assertion fault: range violation (RollbackDynamicSegtree2D::get). ");
        int node = root;
        long long top = 0, bottom = MAX_HEIGHT;
        while(node != -1 && bottom - top > 1){
            const long long middle = top + (bottom - top) / 2;
            if(row < middle){ node = row_left(node); bottom = middle; }
            else{ node = row_right(node); top = middle; }
        }
        return column_get(row_columns(node), col);
    }
    S prod(long long rb, long long cb, long long re, long long ce) const{
        check_rectangle(rb, cb, re, ce, "library assertion fault: range violation (RollbackDynamicSegtree2D::prod). ");
        if(rb == re || cb == ce) return Monoid.e();
        return cpplib_detail::DynamicSegtreeQuery<Monoid>::prod_2d(
            row_nodes, column_nodes, root, 0, MAX_HEIGHT, MAX_WIDTH, rb, re, cb, ce
        );
    }
    S all_prod() const{ return column_value(row_columns(root)); }
    Snapshot snapshot() const{ return operation_count; }
    void undo(){
        if(!can_undo())[[unlikely]]
            throw std::runtime_error("library assertion fault: undo history is empty (RollbackDynamicSegtree2D::undo). ");
        undo_one();
    }
    void rollback(Snapshot target){
        if(target < 0 || operation_count < target)[[unlikely]]
            throw std::runtime_error("library assertion fault: range violation (RollbackDynamicSegtree2D::rollback). ");
        while(target < operation_count) undo_one();
    }

};

#endif  // CPPLIB_SRC_STRUCTURE_SEGTREE_ROLLBACK_ROLLBACK_DYNAMIC_SEGTREE_2D_HPP_INCLUDED
