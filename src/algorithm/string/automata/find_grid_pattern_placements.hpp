#ifndef CPPLIB_SRC_ALGORITHM_STRING_AUTOMATA_FIND_GRID_PATTERN_PLACEMENTS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_STRING_AUTOMATA_FIND_GRID_PATTERN_PLACEMENTS_HPP_INCLUDED

#include <array>
#include <cstddef>
#include <limits>
#include <queue>
#include <stdexcept>
#include <string>
#include <vector>

struct GridPatternPlacement{
    int row = -1;
    int column = -1;
    int direction = -1;
};

inline std::vector<GridPatternPlacement> find_grid_pattern_placements(
    const std::vector<std::string>& grid,
    const std::vector<std::string>& patterns
){
    if(grid.empty() || grid.front().empty())[[unlikely]]{
        throw std::invalid_argument("grid pattern search grid is empty");
    }
    if(grid.size() > static_cast<std::size_t>(
           std::numeric_limits<int>::max()
       ) || grid.front().size() > static_cast<std::size_t>(
           std::numeric_limits<int>::max()
       ))[[unlikely]]{
        throw std::length_error("grid pattern search grid is too large");
    }
    const int row_count = static_cast<int>(grid.size());
    const int column_count = static_cast<int>(grid.front().size());
    for(const auto& row: grid){
        if(static_cast<int>(row.size()) != column_count)[[unlikely]]{
            throw std::invalid_argument("grid pattern search grid is ragged");
        }
        for(const char character: row){
            if(character < 'A' || 'Z' < character)[[unlikely]]{
                throw std::invalid_argument("grid pattern search invalid grid character");
            }
        }
    }
    if(patterns.empty()) return {};
    struct Node{
        std::array<int, 26> next{};
        int link = 0;
        int last_id = -1;
        int first_id = -1;

        Node(){
            next.fill(-1);
        }
    };
    std::vector<Node> nodes(1);
    if(patterns.size() > static_cast<std::size_t>(
        std::numeric_limits<int>::max()
    ))[[unlikely]]{
        throw std::length_error("grid pattern search pattern count is too large");
    }
    std::vector<int> next_id(patterns.size(), -1);
    std::size_t shortest = patterns.front().size();
    for(int pattern_id = 0; pattern_id < static_cast<int>(patterns.size()); ++pattern_id){
        const auto& pattern = patterns[static_cast<std::size_t>(pattern_id)];
        if(pattern.empty())[[unlikely]]{
            throw std::invalid_argument("grid pattern search contains empty pattern");
        }
        if(pattern.size() < shortest) shortest = pattern.size();
        int state = 0;
        for(const char character: pattern){
            if(character < 'A' || 'Z' < character)[[unlikely]]{
                throw std::invalid_argument("grid pattern search invalid pattern character");
            }
            const std::size_t letter = static_cast<std::size_t>(character - 'A');
            int& to = nodes[static_cast<std::size_t>(state)].next[letter];
            if(to == -1){
                if(nodes.size() >= static_cast<std::size_t>(
                    std::numeric_limits<int>::max()
                ))[[unlikely]]{
                    throw std::length_error("grid pattern search dictionary too large");
                }
                const int created = static_cast<int>(nodes.size());
                to = created;
                nodes.emplace_back();
                state = created;
            }else{
                state = to;
            }
        }
        auto& terminal = nodes[static_cast<std::size_t>(state)];
        if(terminal.first_id == -1) terminal.last_id = pattern_id;
        next_id[static_cast<std::size_t>(pattern_id)] = terminal.first_id;
        terminal.first_id = pattern_id;
    }

    std::queue<int> queue;
    for(std::size_t letter = 0; letter < 26; ++letter){
        int& to = nodes[0].next[letter];
        if(to == -1){
            to = 0;
        }else{
            queue.push(to);
        }
    }
    while(!queue.empty()){
        const int vertex = queue.front();
        queue.pop();
        Node& node = nodes[static_cast<std::size_t>(vertex)];
        const Node& failure = nodes[static_cast<std::size_t>(node.link)];
        // Share the suffix list instead of copying matching pattern IDs.
        if(node.first_id == -1){
            node.first_id = failure.first_id;
        }else{
            next_id[static_cast<std::size_t>(node.last_id)] = failure.first_id;
        }
        for(std::size_t letter = 0; letter < 26; ++letter){
            int& to = node.next[letter];
            if(to == -1){
                to = failure.next[letter];
            }else{
                nodes[static_cast<std::size_t>(to)].link = failure.next[letter];
                queue.push(to);
            }
        }
    }

    std::vector<GridPatternPlacement> answer(patterns.size());
    std::size_t remaining = patterns.size();
    constexpr std::array<int, 8> DR = {-1, -1, 0, 1, 1, 1, 0, -1};
    constexpr std::array<int, 8> DC = {0, 1, 1, 1, 0, -1, -1, -1};
    const auto inside = [&](int row, int column){
        return 0 <= row && row < row_count &&
            0 <= column && column < column_count;
    };
    for(int direction = 0; direction < 8; ++direction){
        const int dr = DR[static_cast<std::size_t>(direction)];
        const int dc = DC[static_cast<std::size_t>(direction)];
        // All single-character matches have already been seen after direction 0.
        if(direction == 1 && shortest == 1) shortest = 2;
        if((dr != 0 && grid.size() < shortest) ||
           (dc != 0 && grid.front().size() < shortest)) continue;
        for(int start_row = 0; start_row < row_count; ++start_row){
            // Preserve row-major start order. Only the incoming boundary row
            // can have more than one start for this direction.
            const bool full_row = start_row - dr < 0 || start_row - dr >= row_count;
            if(!full_row && dc == 0) continue;
            if(dr != 0 && static_cast<std::size_t>(
                dr > 0 ? row_count - start_row : start_row + 1
            ) < shortest) continue;
            const int begin = full_row || dc > 0 ? 0 : column_count - 1;
            const int end = full_row ? column_count : begin + 1;
            for(int start_column = begin; start_column < end; ++start_column){
                if(dc != 0 && static_cast<std::size_t>(
                    dc > 0 ? column_count - start_column : start_column + 1
                ) < shortest) continue;
                int state = 0;
                for(int row = start_row, column = start_column;
                    inside(row, column); row += dr, column += dc){
                    state = nodes[static_cast<std::size_t>(state)].next[
                        static_cast<std::size_t>(
                            grid[static_cast<std::size_t>(row)]
                                [static_cast<std::size_t>(column)] - 'A'
                        )
                    ];
                    auto& head = nodes[static_cast<std::size_t>(state)].first_id;
                    if(head == -1) continue;
                    for(int id = head; id != -1; id = next_id[static_cast<std::size_t>(id)]){
                        const auto index = static_cast<std::size_t>(id);
                        // A previous visit also reported the entire shared tail.
                        if(answer[index].direction != -1) break;
                        const int offset = static_cast<int>(patterns[index].size()) - 1;
                        answer[index] = {row - offset * dr, column - offset * dc, direction};
                        if(--remaining == 0) return answer;
                    }
                    head = -1;
                }
            }
        }
    }
    return answer;
}

#endif  // CPPLIB_SRC_ALGORITHM_STRING_AUTOMATA_FIND_GRID_PATTERN_PLACEMENTS_HPP_INCLUDED
