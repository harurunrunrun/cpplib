#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_SPANNING_TREE_DIRECTED_MST_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_SPANNING_TREE_DIRECTED_MST_HPP_INCLUDED

// Pairing-heap contraction/reconstruction adapted from the upstream project:
// graph/directedmst/sol/correct.cpp, revision 04c8de378bab67be926325de2871f0babb8e6451.
// Copyright upstream contributors. SPDX-License-Identifier: Apache-2.0.
// Full license text appears at the end of this header.
// Changes: indexed storage,
// generic costs, infeasibility handling, parent/edge certificates, iterative heaps, allowed-root optimization.

#include <algorithm>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

template<class T>
struct DirectedMstEdge{
    int from;
    int to;
    T cost;
};

template<class T>
struct DirectedMstResult{
    T cost;
    bool exists;
    std::vector<int> parent;
    std::vector<int> parent_edge;
};

template<class T>
DirectedMstResult<T> directed_mst(
    int n,
    int root,
    const std::vector<DirectedMstEdge<T>>& edges,
    [[maybe_unused]] T inf = T{}
){
    if(n <= 0 || root < 0 || root >= n){
        throw std::runtime_error("library assertion fault: range violation (directed_mst).");
    }
    for(const auto& edge: edges){
        if(edge.from < 0 || edge.from >= n || edge.to < 0 || edge.to >= n){
            throw std::runtime_error("library assertion fault: range violation (directed_mst).");
        }
    }
    struct Node{
        int edge;
        int child = -1;
        int next = -1;
        T offset{};
    };
    std::vector<Node> nodes;
    nodes.reserve(edges.size());
    std::vector<int> heap(static_cast<std::size_t>(2 * n), -1);
    const auto meld = [&](int first, int second){
        if(first == -1) return second;
        if(second == -1) return first;
        if(edges[nodes[first].edge].cost + nodes[first].offset
            > edges[nodes[second].edge].cost + nodes[second].offset){
            std::swap(first, second);
        }
        nodes[second].offset -= nodes[first].offset;
        nodes[second].next = nodes[first].child;
        nodes[first].child = second;
        return first;
    };
    for(int index = 0; index < static_cast<int>(edges.size()); ++index){
        nodes.push_back(Node{index});
        const int vertex = edges[index].to;
        heap[vertex] = meld(heap[vertex], index);
    }
    std::vector<int> pairs;
    const auto pop = [&](int top){
        pairs.clear();
        int child = nodes[top].child;
        while(child != -1){
            int first = child;
            child = nodes[first].next;
            nodes[first].next = -1;
            nodes[first].offset += nodes[top].offset;
            int second = -1;
            if(child != -1){
                second = child;
                child = nodes[second].next;
                nodes[second].next = -1;
                nodes[second].offset += nodes[top].offset;
            }
            pairs.push_back(meld(first, second));
        }
        int result = -1;
        for(auto it = pairs.rbegin(); it != pairs.rend(); ++it){
            result = meld(*it, result);
        }
        return result;
    };
    std::vector<int> representative(static_cast<std::size_t>(2 * n), -1);
    std::vector<int> contraction_parent(static_cast<std::size_t>(2 * n), -1);
    const auto find = [&](int vertex){
        int result = vertex;
        while(representative[result] != -1) result = representative[result];
        while(vertex != result){
            const int next = representative[vertex];
            representative[vertex] = result;
            vertex = next;
        }
        return result;
    };
    std::vector<int> visited(static_cast<std::size_t>(2 * n));
    std::vector<int> selected(static_cast<std::size_t>(2 * n), -1);
    DirectedMstResult<T> result{
        T{}, true, std::vector<int>(static_cast<std::size_t>(n), -1),
        std::vector<int>(static_cast<std::size_t>(n), -1)
    };
    result.parent[root] = root;
    int component_count = n;
    int visit_id = 1;
    visited[root] = visit_id;
    for(int start = 0; start < n; ++start){
        if(visited[start]) continue;
        ++visit_id;
        int current = start;
        while(visited[current] == 0 || visited[current] == visit_id){
            if(visited[current] == visit_id){
                const int merged = component_count++;
                int vertex = current;
                do{
                    nodes[heap[vertex]].offset = -edges[selected[vertex]].cost;
                    heap[merged] = meld(heap[merged], heap[vertex]);
                    contraction_parent[vertex] = representative[vertex] = merged;
                    vertex = find(edges[selected[vertex]].from);
                }while(vertex != merged);
                current = merged;
            }
            visited[current] = visit_id;
            while(heap[current] != -1
                && find(edges[nodes[heap[current]].edge].from) == current){
                heap[current] = pop(heap[current]);
            }
            if(heap[current] == -1){
                result.exists = false;
                return result;
            }
            selected[current] = nodes[heap[current]].edge;
            current = find(edges[selected[current]].from);
        }
    }
    std::vector<unsigned char> restored(static_cast<std::size_t>(component_count));
    for(int component = component_count - 1; component >= 0; --component){
        if(component == root || restored[component]) continue;
        const int edge_index = selected[component];
        const auto& edge = edges[edge_index];
        int vertex = edge.to;
        while(vertex != -1 && !restored[vertex]){
            restored[vertex] = 1;
            vertex = contraction_parent[vertex];
        }
        result.cost += edge.cost;
        result.parent[edge.to] = edge.from;
        result.parent_edge[edge.to] = edge_index;
    }
    return result;
}

template<class T>
struct DirectedMstRootChoiceResult{
    int root;
    DirectedMstResult<T> tree;
};

namespace directed_mst_internal{

template<class T>
struct RootChoiceWeight{
    T value{};
    std::int64_t root_edges = 0;
    std::int64_t root_order = 0;

    RootChoiceWeight& operator+=(const RootChoiceWeight& other){
        root_edges += other.root_edges;
        value += other.value;
        root_order += other.root_order;
        return *this;
    }
    RootChoiceWeight& operator-=(const RootChoiceWeight& other){
        root_edges -= other.root_edges;
        value -= other.value;
        root_order -= other.root_order;
        return *this;
    }
    friend RootChoiceWeight operator+(RootChoiceWeight left, const RootChoiceWeight& right){
        return left += right;
    }
    friend RootChoiceWeight operator-(const RootChoiceWeight& weight){
        return {-weight.value, -weight.root_edges, -weight.root_order};
    }
    friend bool operator>(const RootChoiceWeight& left, const RootChoiceWeight& right){
        if(left.root_edges != right.root_edges) return left.root_edges > right.root_edges;
        if(left.value < right.value) return false;
        if(right.value < left.value) return true;
        return left.root_order > right.root_order;
    }
};

} // namespace directed_mst_internal

template<class T>
DirectedMstRootChoiceResult<T> directed_mst_with_root_choices(
    int n,
    const std::vector<int>& allowed_roots,
    const std::vector<DirectedMstEdge<T>>& edges
){
    DirectedMstRootChoiceResult<T> missing{-1, {T{}, false, {}, {}}};
    if(allowed_roots.empty()) return missing;
    if(allowed_roots.size() == 1){
        auto tree = directed_mst(n, allowed_roots[0], edges);
        if(!tree.exists) return missing;
        return {allowed_roots[0], std::move(tree)};
    }

    const auto edge_limit = static_cast<std::size_t>(std::numeric_limits<int>::max());
    if(n <= 0)[[unlikely]]{
        throw std::runtime_error("library assertion fault: range violation (directed_mst).");
    }
    if(n >= std::numeric_limits<int>::max() / 2 || edges.size() > edge_limit)[[unlikely]]{
        throw std::length_error("directed MST with root choices exceeds the index range");
    }
    std::vector<int> roots;
    roots.reserve(std::min(allowed_roots.size(), static_cast<std::size_t>(n)));
    {
        std::vector<bool> seen(n);
        for(int root: allowed_roots){
            if(root < 0 || n <= root)[[unlikely]]{
                throw std::runtime_error("library assertion fault: range violation (directed_mst).");
            }
            if(seen[root]) continue;
            seen[root] = true;
            roots.push_back(root);
        }
    }

    // Fixing the root can stop contraction sooner, especially in dense graphs.
    const auto direct_limit = std::clamp<std::size_t>(edges.size() / n, 8, 32);
    if(roots.size() <= direct_limit){
        auto best = std::move(missing);
        for(int root: roots){
            auto tree = directed_mst(n, root, edges);
            if(tree.exists && (best.root == -1 || tree.cost < best.tree.cost)){
                best = {root, std::move(tree)};
            }
        }
        return best;
    }
    if(roots.size() > edge_limit - edges.size())[[unlikely]]{
        throw std::length_error("directed MST with root choices exceeds the index range");
    }

    // A tree using exactly one artificial edge is rooted at an allowed vertex.
    constexpr bool widen = std::is_integral_v<T> && sizeof(T) <= sizeof(std::uint64_t);
    using Value = std::conditional_t<widen, __int128_t, T>;
    using Cost = directed_mst_internal::RootChoiceWeight<Value>;
    std::vector<DirectedMstEdge<Cost>> augmented;
    augmented.reserve(edges.size() + roots.size());
    for(const auto& edge: edges){
        augmented.push_back({edge.from, edge.to, {static_cast<Value>(edge.cost), 0, 0}});
    }
    for(std::size_t i = 0; i < roots.size(); ++i){
        augmented.push_back({n, roots[i], {Value{}, 1, static_cast<std::int64_t>(i)}});
    }
    auto tree = directed_mst(n + 1, n, augmented);
    if(!tree.exists || tree.cost.root_edges != 1) return missing;
    if constexpr(widen){
        if(tree.cost.value < static_cast<Value>(std::numeric_limits<T>::lowest())
           || tree.cost.value > static_cast<Value>(std::numeric_limits<T>::max()))[[unlikely]]{
            throw std::overflow_error("directed MST cost exceeds the result type");
        }
    }
    const int root = roots[tree.cost.root_order];
    tree.parent.pop_back();
    tree.parent_edge.pop_back();
    tree.parent[root] = root;
    tree.parent_edge[root] = -1;
    return {root, {
        static_cast<T>(std::move(tree.cost.value)), true,
        std::move(tree.parent), std::move(tree.parent_edge)
    }};
}


/*
Third-party license for the adapted portions of this header.

                                 Apache License
                           Version 2.0, January 2004
                        http://www.apache.org/licenses/

   TERMS AND CONDITIONS FOR USE, REPRODUCTION, AND DISTRIBUTION

   1. Definitions.

      "License" shall mean the terms and conditions for use, reproduction,
      and distribution as defined by Sections 1 through 9 of this document.

      "Licensor" shall mean the copyright owner or entity authorized by
      the copyright owner that is granting the License.

      "Legal Entity" shall mean the union of the acting entity and all
      other entities that control, are controlled by, or are under common
      control with that entity. For the purposes of this definition,
      "control" means (i) the power, direct or indirect, to cause the
      direction or management of such entity, whether by contract or
      otherwise, or (ii) ownership of fifty percent (50%) or more of the
      outstanding shares, or (iii) beneficial ownership of such entity.

      "You" (or "Your") shall mean an individual or Legal Entity
      exercising permissions granted by this License.

      "Source" form shall mean the preferred form for making modifications,
      including but not limited to software source code, documentation
      source, and configuration files.

      "Object" form shall mean any form resulting from mechanical
      transformation or translation of a Source form, including but
      not limited to compiled object code, generated documentation,
      and conversions to other media types.

      "Work" shall mean the work of authorship, whether in Source or
      Object form, made available under the License, as indicated by a
      copyright notice that is included in or attached to the work
      (an example is provided in the Appendix below).

      "Derivative Works" shall mean any work, whether in Source or Object
      form, that is based on (or derived from) the Work and for which the
      editorial revisions, annotations, elaborations, or other modifications
      represent, as a whole, an original work of authorship. For the purposes
      of this License, Derivative Works shall not include works that remain
      separable from, or merely link (or bind by name) to the interfaces of,
      the Work and Derivative Works thereof.

      "Contribution" shall mean any work of authorship, including
      the original version of the Work and any modifications or additions
      to that Work or Derivative Works thereof, that is intentionally
      submitted to Licensor for inclusion in the Work by the copyright owner
      or by an individual or Legal Entity authorized to submit on behalf of
      the copyright owner. For the purposes of this definition, "submitted"
      means any form of electronic, verbal, or written communication sent
      to the Licensor or its representatives, including but not limited to
      communication on electronic mailing lists, source code control systems,
      and issue tracking systems that are managed by, or on behalf of, the
      Licensor for the purpose of discussing and improving the Work, but
      excluding communication that is conspicuously marked or otherwise
      designated in writing by the copyright owner as "Not a Contribution."

      "Contributor" shall mean Licensor and any individual or Legal Entity
      on behalf of whom a Contribution has been received by Licensor and
      subsequently incorporated within the Work.

   2. Grant of Copyright License. Subject to the terms and conditions of
      this License, each Contributor hereby grants to You a perpetual,
      worldwide, non-exclusive, no-charge, royalty-free, irrevocable
      copyright license to reproduce, prepare Derivative Works of,
      publicly display, publicly perform, sublicense, and distribute the
      Work and such Derivative Works in Source or Object form.

   3. Grant of Patent License. Subject to the terms and conditions of
      this License, each Contributor hereby grants to You a perpetual,
      worldwide, non-exclusive, no-charge, royalty-free, irrevocable
      (except as stated in this section) patent license to make, have made,
      use, offer to sell, sell, import, and otherwise transfer the Work,
      where such license applies only to those patent claims licensable
      by such Contributor that are necessarily infringed by their
      Contribution(s) alone or by combination of their Contribution(s)
      with the Work to which such Contribution(s) was submitted. If You
      institute patent litigation against any entity (including a
      cross-claim or counterclaim in a lawsuit) alleging that the Work
      or a Contribution incorporated within the Work constitutes direct
      or contributory patent infringement, then any patent licenses
      granted to You under this License for that Work shall terminate
      as of the date such litigation is filed.

   4. Redistribution. You may reproduce and distribute copies of the
      Work or Derivative Works thereof in any medium, with or without
      modifications, and in Source or Object form, provided that You
      meet the following conditions:

      (a) You must give any other recipients of the Work or
          Derivative Works a copy of this License; and

      (b) You must cause any modified files to carry prominent notices
          stating that You changed the files; and

      (c) You must retain, in the Source form of any Derivative Works
          that You distribute, all copyright, patent, trademark, and
          attribution notices from the Source form of the Work,
          excluding those notices that do not pertain to any part of
          the Derivative Works; and

      (d) If the Work includes a "NOTICE" text file as part of its
          distribution, then any Derivative Works that You distribute must
          include a readable copy of the attribution notices contained
          within such NOTICE file, excluding those notices that do not
          pertain to any part of the Derivative Works, in at least one
          of the following places: within a NOTICE text file distributed
          as part of the Derivative Works; within the Source form or
          documentation, if provided along with the Derivative Works; or,
          within a display generated by the Derivative Works, if and
          wherever such third-party notices normally appear. The contents
          of the NOTICE file are for informational purposes only and
          do not modify the License. You may add Your own attribution
          notices within Derivative Works that You distribute, alongside
          or as an addendum to the NOTICE text from the Work, provided
          that such additional attribution notices cannot be construed
          as modifying the License.

      You may add Your own copyright statement to Your modifications and
      may provide additional or different license terms and conditions
      for use, reproduction, or distribution of Your modifications, or
      for any such Derivative Works as a whole, provided Your use,
      reproduction, and distribution of the Work otherwise complies with
      the conditions stated in this License.

   5. Submission of Contributions. Unless You explicitly state otherwise,
      any Contribution intentionally submitted for inclusion in the Work
      by You to the Licensor shall be under the terms and conditions of
      this License, without any additional terms or conditions.
      Notwithstanding the above, nothing herein shall supersede or modify
      the terms of any separate license agreement you may have executed
      with Licensor regarding such Contributions.

   6. Trademarks. This License does not grant permission to use the trade
      names, trademarks, service marks, or product names of the Licensor,
      except as required for reasonable and customary use in describing the
      origin of the Work and reproducing the content of the NOTICE file.

   7. Disclaimer of Warranty. Unless required by applicable law or
      agreed to in writing, Licensor provides the Work (and each
      Contributor provides its Contributions) on an "AS IS" BASIS,
      WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or
      implied, including, without limitation, any warranties or conditions
      of TITLE, NON-INFRINGEMENT, MERCHANTABILITY, or FITNESS FOR A
      PARTICULAR PURPOSE. You are solely responsible for determining the
      appropriateness of using or redistributing the Work and assume any
      risks associated with Your exercise of permissions under this License.

   8. Limitation of Liability. In no event and under no legal theory,
      whether in tort (including negligence), contract, or otherwise,
      unless required by applicable law (such as deliberate and grossly
      negligent acts) or agreed to in writing, shall any Contributor be
      liable to You for damages, including any direct, indirect, special,
      incidental, or consequential damages of any character arising as a
      result of this License or out of the use or inability to use the
      Work (including but not limited to damages for loss of goodwill,
      work stoppage, computer failure or malfunction, or any and all
      other commercial damages or losses), even if such Contributor
      has been advised of the possibility of such damages.

   9. Accepting Warranty or Additional Liability. While redistributing
      the Work or Derivative Works thereof, You may choose to offer,
      and charge a fee for, acceptance of support, warranty, indemnity,
      or other liability obligations and/or rights consistent with this
      License. However, in accepting such obligations, You may act only
      on Your own behalf and on Your sole responsibility, not on behalf
      of any other Contributor, and only if You agree to indemnify,
      defend, and hold each Contributor harmless for any liability
      incurred by, or claims asserted against, such Contributor by reason
      of your accepting any such warranty or additional liability.

   END OF TERMS AND CONDITIONS

   APPENDIX: How to apply the Apache License to your work.

      To apply the Apache License to your work, attach the following
      boilerplate notice, with the fields enclosed by brackets "[]"
      replaced with your own identifying information. (Don't include
      the brackets!)  The text should be enclosed in the appropriate
      comment syntax for the file format. We also recommend that a
      file or class name and description of purpose be included on the
      same "printed page" as the copyright notice for easier
      identification within third-party archives.

   Copyright 2024 Kohei Morita

   Licensed under the Apache License, Version 2.0 (the "License");
   you may not use this file except in compliance with the License.
   You may obtain a copy of the License at

       http://www.apache.org/licenses/LICENSE-2.0

   Unless required by applicable law or agreed to in writing, software
   distributed under the License is distributed on an "AS IS" BASIS,
   WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
   See the License for the specific language governing permissions and
   limitations under the License.
*/

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_SPANNING_TREE_DIRECTED_MST_HPP_INCLUDED
