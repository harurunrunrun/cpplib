#ifndef CPPLIB_SRC_STRUCTURE_SEGTREE_DETAIL_SEGTREE_HISTORY_LINK_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_SEGTREE_DETAIL_SEGTREE_HISTORY_LINK_HPP_INCLUDED

namespace cpplib_detail{

// 各ノードの履歴を新しい順に、長さ 2^k - 1 のブロックに分ける。
struct SegtreeHistoryLink{
    int version;
    int previous;
    int next_block;
    int next_version;
    int length;

    static SegtreeHistoryLink prepend(const auto& links, int first, int version){
        const int second = first == -1 ? -1 : links[first].next_block;
        // 同じ長さのブロックは先頭の 2 個だけ許し、次の追加時にまとめる。
        if(second != -1 && links[first].length == links[second].length){
            return {version, first, links[second].next_block, links[second].next_version,
                2 * links[first].length + 1};
        }
        return {version, first, first, first == -1 ? 0 : links[first].version, 1};
    }

    static int find(const auto& links, int change, int target){
        while(change != -1 && links[change].version > target){
            const auto& link = links[change];
            // 次のブロックの先頭が指定版以上なら、今のブロック全体を飛ばせる。
            change = link.next_version >= target ? link.next_block : link.previous;
        }
        return change;
    }
};

} // namespace cpplib_detail

#endif  // CPPLIB_SRC_STRUCTURE_SEGTREE_DETAIL_SEGTREE_HISTORY_LINK_HPP_INCLUDED
