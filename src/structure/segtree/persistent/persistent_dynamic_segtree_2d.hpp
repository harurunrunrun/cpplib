#ifndef CPPLIB_SRC_STRUCTURE_SEGTREE_PERSISTENT_PERSISTENT_DYNAMIC_SEGTREE_2D_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_SEGTREE_PERSISTENT_PERSISTENT_DYNAMIC_SEGTREE_2D_HPP_INCLUDED
#include "../../array/static_or_vector.hpp"
#include "../detail/dynamic_segtree_traversal.hpp"

#include <array>
#include <cstddef>
#include <limits>
#include <optional>
#include <stdexcept>
#include <type_traits>

template<
    auto Monoid,
    long long MAX_HEIGHT = -1,
    long long MAX_WIDTH = -1,
    int MAX_ROW_NODES = -1,
    int MAX_COLUMN_NODES = -1,
    int MAX_VERSIONS = -1
>
struct PersistentDynamicSegtree2D{
    static_assert(0 < MAX_HEIGHT && MAX_HEIGHT < 0x3fffffffffffffffLL);
    static_assert(0 < MAX_WIDTH && MAX_WIDTH < 0x3fffffffffffffffLL);
    static_assert(MAX_ROW_NODES >= 0 && MAX_COLUMN_NODES >= 0 && MAX_VERSIONS >= 0);
    static_assert(MAX_VERSIONS < std::numeric_limits<int>::max());

    using monoid_type = std::remove_cvref_t<decltype(Monoid)>;
    using S = typename monoid_type::S;

private:
    using ColumnPath = cpplib_detail::DynamicSegtreeColumnPath;

    struct ColumnNode{
        int left = -1;
        int right = -1;
        S value;
        explicit ColumnNode(const S& value_): value(value_){}
    };

    struct RowNode{
        int left = -1;
        int right = -1;
        int columns = -1;
    };

    std::array<std::optional<RowNode>, MAX_ROW_NODES> row_nodes;
    std::array<std::optional<ColumnNode>, MAX_COLUMN_NODES> column_nodes;
    std::array<int, MAX_VERSIONS + 1> roots{};
    int row_count = 0;
    int column_count = 0;
    int version_count = 1;

    int row_left(int node) const{
        return node == -1 ? -1 : row_nodes[static_cast<std::size_t>(node)]->left;
    }

    int row_right(int node) const{
        return node == -1 ? -1 : row_nodes[static_cast<std::size_t>(node)]->right;
    }

    int row_columns(int node) const{
        return node == -1 ? -1 : row_nodes[static_cast<std::size_t>(node)]->columns;
    }

    int column_left(int node) const{
        return node == -1 ? -1 : column_nodes[static_cast<std::size_t>(node)]->left;
    }

    int column_right(int node) const{
        return node == -1 ? -1 : column_nodes[static_cast<std::size_t>(node)]->right;
    }

    S column_value(int node) const{
        return node == -1 ? Monoid.e() : column_nodes[static_cast<std::size_t>(node)]->value;
    }

    int clone_row(int source){
        const int result = row_count++;
        row_nodes[static_cast<std::size_t>(result)].emplace();
        if(source != -1){
            *row_nodes[static_cast<std::size_t>(result)] =
                *row_nodes[static_cast<std::size_t>(source)];
        }
        return result;
    }

    int make_column(int left, int right, const S& value){
        auto& node = column_nodes[static_cast<std::size_t>(column_count)].emplace(value);
        node.left = left;
        node.right = right;
        return column_count++;
    }

    int column_set(int source, const ColumnPath& path, const S& value){
        std::array<int, 62> siblings;
        for(int i = 0; i + 1 < path.size; ++i){
            const int left = column_left(source), right = column_right(source);
            siblings[i] = path.right[i] ? left : right;
            source = path.right[i] ? right : left;
        }
        int child = make_column(-1, -1, value);
        for(int i = path.size - 2; i >= 0; --i){
            const int left = path.right[i] ? siblings[i] : child;
            const int right = path.right[i] ? child : siblings[i];
            child = make_column(left, right, Monoid.op(column_value(left), column_value(right)));
        }
        return child;
    }

    S column_get(
        int node,
        long long left,
        long long right,
        long long position
    ) const{
        if(node == -1) return Monoid.e();
        if(right - left == 1) return column_value(node);
        const long long middle = left + (right - left) / 2;
        if(position < middle) return column_get(column_left(node), left, middle, position);
        return column_get(column_right(node), middle, right, position);
    }

    int row_set(const cpplib_detail::DynamicSegtreePath& rows, const ColumnPath& cols, const S& value){
        int child = -1;
        S next = value;
        for(int i = rows.size - 1; i >= 0; --i){
            const int current = clone_row(rows.nodes[i]);
            auto& node = *row_nodes[static_cast<std::size_t>(current)];
            if(i + 1 != rows.size){
                // 更新した側の集計値は next にあるので、反対側だけを調べる。
                const int sibling = rows.right[i] ? node.left : node.right;
                const S other = column_value(cols.leaf(column_nodes, row_columns(sibling)));
                next = rows.right[i] ? Monoid.op(other, next) : Monoid.op(next, other);
                if(rows.right[i]) node.right = child;
                else node.left = child;
            }
            node.columns = column_set(node.columns, cols, next);
            child = current;
        }
        return child;
    }

    S row_get(
        int node,
        long long top,
        long long bottom,
        long long row,
        long long col
    ) const{
        if(node == -1) return Monoid.e();
        if(bottom - top == 1){
            return column_get(row_columns(node), 0, MAX_WIDTH, col);
        }
        const long long middle = top + (bottom - top) / 2;
        if(row < middle) return row_get(row_left(node), top, middle, row, col);
        return row_get(row_right(node), middle, bottom, row, col);
    }

    void check_version(int version, const char* message) const{
        if(version < 0 || version_count <= version)[[unlikely]]{
            throw std::runtime_error(message);
        }
    }

    static void check_point(long long row, long long col, const char* message){
        if(row < 0 || MAX_HEIGHT <= row || col < 0 || MAX_WIDTH <= col)[[unlikely]]{
            throw std::runtime_error(message);
        }
    }

    static void check_rectangle(
        long long row_begin,
        long long col_begin,
        long long row_end,
        long long col_end,
        const char* message
    ){
        if(row_begin < 0 || row_end < row_begin || MAX_HEIGHT < row_end ||
            col_begin < 0 || col_end < col_begin || MAX_WIDTH < col_end)[[unlikely]]{
            throw std::runtime_error(message);
        }
    }

    void reset_rows(int snapshot){
        while(snapshot < row_count){
            row_nodes[static_cast<std::size_t>(--row_count)].reset();
        }
    }

    void reset_columns(int snapshot){
        while(snapshot < column_count){
            column_nodes[static_cast<std::size_t>(--column_count)].reset();
        }
    }

public:
    PersistentDynamicSegtree2D(){ roots.fill(-1); }
    PersistentDynamicSegtree2D(const PersistentDynamicSegtree2D&) = delete;
    PersistentDynamicSegtree2D& operator=(const PersistentDynamicSegtree2D&) = delete;

    int versions() const{ return version_count; }
    int latest_version() const{ return version_count - 1; }
    int row_nodes_used() const{ return row_count; }
    int column_nodes_used() const{ return column_count; }

    int set(int version, long long row, long long col, const S& value){
        check_version(version, "library assertion fault: range violation (PersistentDynamicSegtree2D::set). ");
        check_point(row, col, "library assertion fault: range violation (PersistentDynamicSegtree2D::set). ");
        if(version_count > MAX_VERSIONS)[[unlikely]]{
            throw std::runtime_error("library assertion fault: version capacity exceeded (PersistentDynamicSegtree2D::set). ");
        }
        const cpplib_detail::DynamicSegtreePath rows(
            row_nodes, roots[static_cast<std::size_t>(version)], MAX_HEIGHT, row
        );
        const ColumnPath cols(MAX_WIDTH, col);
        const int rows_needed = rows.size;
        const int columns_needed = rows.size * cols.size;
        if(static_cast<long long>(row_count) + rows_needed > MAX_ROW_NODES)[[unlikely]]{
            throw std::runtime_error("library assertion fault: row node capacity exceeded (PersistentDynamicSegtree2D::set). ");
        }
        if(static_cast<long long>(column_count) + columns_needed > MAX_COLUMN_NODES)[[unlikely]]{
            throw std::runtime_error("library assertion fault: column node capacity exceeded (PersistentDynamicSegtree2D::set). ");
        }

        const int row_snapshot = row_count;
        const int column_snapshot = column_count;
        try{
            roots[static_cast<std::size_t>(version_count)] = row_set(rows, cols, value);
        }catch(...){
            reset_columns(column_snapshot);
            reset_rows(row_snapshot);
            throw;
        }
        return version_count++;
    }

    int set(long long row, long long col, const S& value){
        return set(latest_version(), row, col, value);
    }

    int apply(int version, long long row, long long col, const S& value){
        return set(version, row, col, Monoid.op(get(version, row, col), value));
    }

    int apply(long long row, long long col, const S& value){
        return apply(latest_version(), row, col, value);
    }

    int fork(int version){
        check_version(version, "library assertion fault: range violation (PersistentDynamicSegtree2D::fork). ");
        if(version_count > MAX_VERSIONS)[[unlikely]]{
            throw std::runtime_error("library assertion fault: version capacity exceeded (PersistentDynamicSegtree2D::fork). ");
        }
        roots[static_cast<std::size_t>(version_count)] = roots[static_cast<std::size_t>(version)];
        return version_count++;
    }

    S get(int version, long long row, long long col) const{
        check_version(version, "library assertion fault: range violation (PersistentDynamicSegtree2D::get). ");
        check_point(row, col, "library assertion fault: range violation (PersistentDynamicSegtree2D::get). ");
        return row_get(
            roots[static_cast<std::size_t>(version)],
            0,
            MAX_HEIGHT,
            row,
            col
        );
    }

    S get(long long row, long long col) const{
        return get(latest_version(), row, col);
    }

    S prod(
        int version,
        long long row_begin,
        long long col_begin,
        long long row_end,
        long long col_end
    ) const{
        check_version(version, "library assertion fault: range violation (PersistentDynamicSegtree2D::prod). ");
        check_rectangle(
            row_begin,
            col_begin,
            row_end,
            col_end,
            "library assertion fault: range violation (PersistentDynamicSegtree2D::prod). "
        );
        if(row_begin == row_end || col_begin == col_end) return Monoid.e();
        return cpplib_detail::DynamicSegtreeQuery<Monoid>::prod_2d(
            row_nodes, column_nodes, roots[static_cast<std::size_t>(version)],
            0, MAX_HEIGHT, MAX_WIDTH, row_begin, row_end, col_begin, col_end
        );
    }

    S prod(
        long long row_begin,
        long long col_begin,
        long long row_end,
        long long col_end
    ) const{
        return prod(latest_version(), row_begin, col_begin, row_end, col_end);
    }

    S all_prod(int version) const{
        check_version(version, "library assertion fault: range violation (PersistentDynamicSegtree2D::all_prod). ");
        return column_value(row_columns(roots[static_cast<std::size_t>(version)]));
    }

    S all_prod() const{ return all_prod(latest_version()); }
};

// Capacity omitted: vectors grow with live nodes, versions and history.
template<auto Monoid>
struct PersistentDynamicSegtree2D<Monoid, -1, -1, -1, -1, -1> {
    long long MAX_HEIGHT = 0;
    long long MAX_WIDTH = 0;
    static constexpr int MAX_ROW_NODES = (std::numeric_limits<int>::max() - 1);
    static constexpr int MAX_COLUMN_NODES = (std::numeric_limits<int>::max() - 1);
    static constexpr int MAX_VERSIONS = (std::numeric_limits<int>::max() - 1);

    void initialize_storage(long long height, long long width){
        if(height < 0 || height >= 0x3fffffffffffffffLL) throw std::length_error("segment tree shape");
        MAX_HEIGHT = height;
        if(width < 0 || width >= 0x3fffffffffffffffLL) throw std::length_error("segment tree shape");
        MAX_WIDTH = width;
        roots.resize(1);
    }

    using monoid_type = std::remove_cvref_t<decltype(Monoid)>;
    using S = typename monoid_type::S;

private:
    using ColumnPath = cpplib_detail::DynamicSegtreeColumnPath;

    struct ColumnNode{
        int left = -1;
        int right = -1;
        S value;
        explicit ColumnNode(const S& value_): value(value_){}
    };

    struct RowNode{
        int left = -1;
        int right = -1;
        int columns = -1;
    };

    cpplib_detail::StaticOrVector<std::optional<RowNode>, -1> row_nodes;
    cpplib_detail::StaticOrVector<std::optional<ColumnNode>, -1> column_nodes;
    cpplib_detail::StaticOrVector<int, -1> roots{};
    int row_count = 0;
    int column_count = 0;
    int version_count = 1;

    int row_left(int node) const{
        return node == -1 ? -1 : row_nodes[static_cast<std::size_t>(node)]->left;
    }

    int row_right(int node) const{
        return node == -1 ? -1 : row_nodes[static_cast<std::size_t>(node)]->right;
    }

    int row_columns(int node) const{
        return node == -1 ? -1 : row_nodes[static_cast<std::size_t>(node)]->columns;
    }

    int column_left(int node) const{
        return node == -1 ? -1 : column_nodes[static_cast<std::size_t>(node)]->left;
    }

    int column_right(int node) const{
        return node == -1 ? -1 : column_nodes[static_cast<std::size_t>(node)]->right;
    }

    S column_value(int node) const{
        return node == -1 ? Monoid.e() : column_nodes[static_cast<std::size_t>(node)]->value;
    }

    int clone_row(int source){
        const int result = row_count++;
        row_nodes[static_cast<std::size_t>(result)].emplace();
        if(source != -1){
            *row_nodes[static_cast<std::size_t>(result)] =
                *row_nodes[static_cast<std::size_t>(source)];
        }
        return result;
    }

    int make_column(int left, int right, const S& value){
        auto& node = column_nodes[static_cast<std::size_t>(column_count)].emplace(value);
        node.left = left;
        node.right = right;
        return column_count++;
    }

    int column_set(int source, const ColumnPath& path, const S& value){
        std::array<int, 62> siblings;
        for(int i = 0; i + 1 < path.size; ++i){
            const int left = column_left(source), right = column_right(source);
            siblings[i] = path.right[i] ? left : right;
            source = path.right[i] ? right : left;
        }
        int child = make_column(-1, -1, value);
        for(int i = path.size - 2; i >= 0; --i){
            const int left = path.right[i] ? siblings[i] : child;
            const int right = path.right[i] ? child : siblings[i];
            child = make_column(left, right, Monoid.op(column_value(left), column_value(right)));
        }
        return child;
    }

    S column_get(
        int node,
        long long left,
        long long right,
        long long position
    ) const{
        if(node == -1) return Monoid.e();
        if(right - left == 1) return column_value(node);
        const long long middle = left + (right - left) / 2;
        if(position < middle) return column_get(column_left(node), left, middle, position);
        return column_get(column_right(node), middle, right, position);
    }

    int row_set(const cpplib_detail::DynamicSegtreePath& rows, const ColumnPath& cols, const S& value){
        int child = -1;
        S next = value;
        for(int i = rows.size - 1; i >= 0; --i){
            const int current = clone_row(rows.nodes[i]);
            auto& node = *row_nodes[static_cast<std::size_t>(current)];
            if(i + 1 != rows.size){
                // 更新した側の集計値は next にあるので、反対側だけを調べる。
                const int sibling = rows.right[i] ? node.left : node.right;
                const S other = column_value(cols.leaf(column_nodes, row_columns(sibling)));
                next = rows.right[i] ? Monoid.op(other, next) : Monoid.op(next, other);
                if(rows.right[i]) node.right = child;
                else node.left = child;
            }
            node.columns = column_set(node.columns, cols, next);
            child = current;
        }
        return child;
    }

    S row_get(
        int node,
        long long top,
        long long bottom,
        long long row,
        long long col
    ) const{
        if(node == -1) return Monoid.e();
        if(bottom - top == 1){
            return column_get(row_columns(node), 0, MAX_WIDTH, col);
        }
        const long long middle = top + (bottom - top) / 2;
        if(row < middle) return row_get(row_left(node), top, middle, row, col);
        return row_get(row_right(node), middle, bottom, row, col);
    }

    void check_version(int version, const char* message) const{
        if(version < 0 || version_count <= version)[[unlikely]]{
            throw std::runtime_error(message);
        }
    }

    void check_point(long long row, long long col, const char* message) const{
        if(row < 0 || MAX_HEIGHT <= row || col < 0 || MAX_WIDTH <= col)[[unlikely]]{
            throw std::runtime_error(message);
        }
    }

    void check_rectangle(
        long long row_begin,
        long long col_begin,
        long long row_end,
        long long col_end,
        const char* message
    ) const{
        if(row_begin < 0 || row_end < row_begin || MAX_HEIGHT < row_end ||
            col_begin < 0 || col_end < col_begin || MAX_WIDTH < col_end)[[unlikely]]{
            throw std::runtime_error(message);
        }
    }

    void reset_rows(int snapshot){
        while(snapshot < row_count){
            row_nodes[static_cast<std::size_t>(--row_count)].reset();
        }
    }

    void reset_columns(int snapshot){
        while(snapshot < column_count){
            column_nodes[static_cast<std::size_t>(--column_count)].reset();
        }
    }

public:
    PersistentDynamicSegtree2D(long long height = 0, long long width = 0){
        initialize_storage(height, width); roots.fill(-1); }
    PersistentDynamicSegtree2D(const PersistentDynamicSegtree2D&) = delete;
    PersistentDynamicSegtree2D& operator=(const PersistentDynamicSegtree2D&) = delete;

    int versions() const{ return version_count; }
    int latest_version() const{ return version_count - 1; }
    int row_nodes_used() const{ return row_count; }
    int column_nodes_used() const{ return column_count; }

    int set(int version, long long row, long long col, const S& value){
        roots.ensure(static_cast<std::size_t>(version_count) + 1);
        check_version(version, "library assertion fault: range violation (PersistentDynamicSegtree2D::set). ");
        check_point(row, col, "library assertion fault: range violation (PersistentDynamicSegtree2D::set). ");
        if(version_count > MAX_VERSIONS)[[unlikely]]{
            throw std::runtime_error("library assertion fault: version capacity exceeded (PersistentDynamicSegtree2D::set). ");
        }
        const cpplib_detail::DynamicSegtreePath rows(
            row_nodes, roots[static_cast<std::size_t>(version)], MAX_HEIGHT, row
        );
        const ColumnPath cols(MAX_WIDTH, col);
        const int rows_needed = rows.size;
        const int columns_needed = rows.size * cols.size;
        if(static_cast<long long>(row_count) + rows_needed > MAX_ROW_NODES)[[unlikely]]{
            throw std::runtime_error("library assertion fault: row node capacity exceeded (PersistentDynamicSegtree2D::set). ");
        }
        if(static_cast<long long>(column_count) + columns_needed > MAX_COLUMN_NODES)[[unlikely]]{
            throw std::runtime_error("library assertion fault: column node capacity exceeded (PersistentDynamicSegtree2D::set). ");
        }

        cpplib_detail::ensure_dynamic_segtree_storage(row_nodes, static_cast<std::size_t>(row_count) + rows_needed);
        cpplib_detail::ensure_dynamic_segtree_storage(column_nodes, static_cast<std::size_t>(column_count) + columns_needed);
        const int row_snapshot = row_count;
        const int column_snapshot = column_count;
        try{
            roots[static_cast<std::size_t>(version_count)] = row_set(rows, cols, value);
        }catch(...){
            reset_columns(column_snapshot);
            reset_rows(row_snapshot);
            throw;
        }
        return version_count++;
    }

    int set(long long row, long long col, const S& value){
        return set(latest_version(), row, col, value);
    }

    int apply(int version, long long row, long long col, const S& value){
        return set(version, row, col, Monoid.op(get(version, row, col), value));
    }

    int apply(long long row, long long col, const S& value){
        return apply(latest_version(), row, col, value);
    }

    int fork(int version){
        roots.ensure(static_cast<std::size_t>(version_count) + 1);
        check_version(version, "library assertion fault: range violation (PersistentDynamicSegtree2D::fork). ");
        if(version_count > MAX_VERSIONS)[[unlikely]]{
            throw std::runtime_error("library assertion fault: version capacity exceeded (PersistentDynamicSegtree2D::fork). ");
        }
        roots[static_cast<std::size_t>(version_count)] = roots[static_cast<std::size_t>(version)];
        return version_count++;
    }

    S get(int version, long long row, long long col) const{
        check_version(version, "library assertion fault: range violation (PersistentDynamicSegtree2D::get). ");
        check_point(row, col, "library assertion fault: range violation (PersistentDynamicSegtree2D::get). ");
        return row_get(
            roots[static_cast<std::size_t>(version)],
            0,
            MAX_HEIGHT,
            row,
            col
        );
    }

    S get(long long row, long long col) const{
        return get(latest_version(), row, col);
    }

    S prod(
        int version,
        long long row_begin,
        long long col_begin,
        long long row_end,
        long long col_end
    ) const{
        check_version(version, "library assertion fault: range violation (PersistentDynamicSegtree2D::prod). ");
        check_rectangle(
            row_begin,
            col_begin,
            row_end,
            col_end,
            "library assertion fault: range violation (PersistentDynamicSegtree2D::prod). "
        );
        if(row_begin == row_end || col_begin == col_end) return Monoid.e();
        return cpplib_detail::DynamicSegtreeQuery<Monoid>::prod_2d(
            row_nodes, column_nodes, roots[static_cast<std::size_t>(version)],
            0, MAX_HEIGHT, MAX_WIDTH, row_begin, row_end, col_begin, col_end
        );
    }

    S prod(
        long long row_begin,
        long long col_begin,
        long long row_end,
        long long col_end
    ) const{
        return prod(latest_version(), row_begin, col_begin, row_end, col_end);
    }

    S all_prod(int version) const{
        check_version(version, "library assertion fault: range violation (PersistentDynamicSegtree2D::all_prod). ");
        return column_value(row_columns(roots[static_cast<std::size_t>(version)]));
    }

    S all_prod() const{ return all_prod(latest_version()); }

};

#endif  // CPPLIB_SRC_STRUCTURE_SEGTREE_PERSISTENT_PERSISTENT_DYNAMIC_SEGTREE_2D_HPP_INCLUDED
