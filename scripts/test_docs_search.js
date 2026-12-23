"use strict";

const assert = require("node:assert/strict");
const createSearch = require("../.competitive-verifier/docs/static/assets/js/library-search.js");
global.window = {};
require(process.argv[2]);
const search = createSearch(window.cpplibSearchIndex);

function expectInTop(query, file, count = 1) {
    const top = search(query).slice(0, count).map(hit => hit.row.path.split("/").pop());
    assert.ok(top.includes(file + ".hpp"), query + " → " + top.join(", "));
}

expectInTop("ＤＳＵ", "dsu");
expectInTop("FenwickTree", "fenwick_tree");
expectInTop("GRL_1_A", "dijkstra");
expectInTop("A*", "heuristic_search");
expectInTop("重みが0か1の最短路", "zero_one_bfs", 3);
expectInTop("最大フロー", "dinic", 3);
expectInTop("負の辺を含む最短路", "bellman_ford", 3);
expectInTop("区間で k 番目に小さい値", "wavelet_matrix", 3);
expectInTop("グループの合併を取り消したい", "rollback_dsu", 3);
expectInTop("route with zero or one cost", "zero_one_bfs", 3);
expectInTop("cluster vectors around centroids", "kmeans", 3);
for (const query of ["", "  ", "zyxqnomatch12345"]) assert.deepEqual(search(query), []);

// Corrections are opt-in. A misspelling must never silently replace the query.
assert.equal(search.suggest("dijsktra")[0], "Dijkstra");
assert.equal(search.suggest("セグメト木")[0], "セグメント木");
assert.equal(search.suggest("ＦｅｎｗｉｋＴｒｅｅ")[0], "Fenwick Tree");
for (const query of ["", "ab", "ＤＳＵ", "A*", "Dijkstra", "ダイクストラ", "tree", "GRL_1_A", "zyxqnomatch12345"]) {
    assert.deepEqual(search.suggest(query), []);
}
assert.deepEqual(search("dijsktra"), []);

// No term in the query occurs in the second page. A shared concept connects it.
function page(title, summary) {
    return {path: "src/" + title + ".hpp", title, summary, api: "", aliases: ""};
}
const related = createSearch([
    page("routing", "paths fare"), page("paths", "fare"), page("other", "sequences"),
]);
assert.deepEqual(related("routing").map(hit => hit.row.title), ["routing", "paths"]);
