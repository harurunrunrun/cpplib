"use strict";

const assert = require("node:assert/strict");
const assets = "../.competitive-verifier/docs/static/assets/js/";
const {createSearch, filterByLicense, githubFile} = require(assets + "cross-search.js");
global.window = {};
require(assets + "cross-library-catalog.js");
require(assets + "cross-library-paths.js");
const {crossLibraryCatalog: catalog, crossLibraryPaths: index} = window;

assert.deepEqual(catalog.map(lib => lib.repo).sort(), Object.keys(index).sort());
for (const lib of catalog) {
    assert.match(lib.repo, /^[\w.-]+\/[\w.-]+$/);
    assert.match(lib.rev, /^[a-f0-9]{40}$/);
    assert.ok(lib.summary && lib.license);
    assert.doesNotMatch(lib.license, /利用禁止/, lib.repo);
    if (lib.license !== "不明") assert.ok(lib.terms, lib.repo);
    if (lib.docs && lib.docs !== "index.html") assert.equal(new URL(lib.docs).protocol, "https:");
    const {paths, rev, root} = index[lib.repo];
    assert.equal(lib.rev, rev);
    assert.equal(lib.root || "", root);
    assert.ok(paths.length);
    assert.equal(new Set(paths).size, paths.length);
    for (const path of paths) {
        assert.ok(path.startsWith(root));
        assert.doesNotMatch(path, /(^|\/)(tests?|verify|examples?)\/|\.test\.\w+$/i);
        const url = new URL(githubFile(lib, path));
        assert.equal(url.origin, "https://github.com");
        assert.equal(decodeURIComponent(url.pathname), "/" + lib.repo + "/blob/" + rev + "/" + path);
        assert.equal(url.search + url.hash, "");
    }
}

const search = createSearch(catalog, index);
const all = search("");
assert.equal(all.length, catalog.length);
assert.deepEqual(search("no_such_algorithm_xyz9876"), []);
assert.deepEqual(search("セグメント木"), search("segment_tree"));
assert.deepEqual(search("ＤＳＵ"), search("Union-Find"));
assert.deepEqual(search("遅延セグメント木"), search("lazy segment tree"));
assert.ok(search("最小費用流").some(hit => hit.files.some(f => f.path === "atcoder/mincostflow.hpp")));
assert.ok(search("ダイクストラ").some(hit => hit.files.some(f => f.path.endsWith("/dijkstra.hpp"))));
assert.ok(!search("Dijkstra").some(hit => hit.files.some(f => f.path.endsWith("/bellman_ford.hpp"))));

const acl = search("AtCoder DSU").find(hit => hit.lib.repo === "atcoder/ac-library");
assert.equal(acl.files[0].path, "atcoder/dsu.hpp");
assert.equal(acl.lib.license, "CC0-1.0");
assert.equal(githubFile(acl.lib, "dir/a+b #1.hpp"),
    "https://github.com/atcoder/ac-library/blob/" + acl.lib.rev + "/dir/a%2Bb%20%231.hpp");

assert.deepEqual(filterByLicense(all, []), all);
for (const names of [["不明"], ["MIT"], ["CC0-1.0", "Unlicense"], ["MIT", "不明"]]) {
    const filtered = filterByLicense(search("segtree"), names);
    assert.deepEqual(new Set(filtered.map(hit => hit.lib.license)), new Set(names));
    assert.equal(filtered.length, search("segtree").filter(hit => names.includes(hit.lib.license)).length);
}
assert.deepEqual(filterByLicense([acl], ["MIT"]), []);
assert.throws(() => createSearch(catalog, {}), /Outdated index/);
console.log("OK:", all.length, "libraries,", all.reduce((n, hit) => n + hit.files.length, 0), "files");
