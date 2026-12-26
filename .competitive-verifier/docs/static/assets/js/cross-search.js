"use strict";

// Match spelling variants against actual paths. Never infer a file's license.
const variants = [
    "セグメント木 セグ木 segtree segmenttree",
    "遅延セグメント木 遅延セグ木 lazysegtree lazysegmenttree segtreelazy segmenttreelazy",
    "双対セグメント木 dualsegtree dualsegmenttree",
    "永続セグメント木 persistentsegtree persistentsegmenttree",
    "セグメント木beats segtreebeats segmenttreebeats",
    "unionfind unionfindtree dsu disjointset 互いに素な集合 素集合データ構造",
    "重み付きunionfind weightedunionfind potentializeddsu weighteddsu potentializedunionfind",
    "フェニック木 フェニックツリー bit fenwick fenwicktree binaryindexedtree",
    "ウェーブレット行列 ウェーブレット木 waveletmatrix wavelettree",
    "累積和 prefixsum cumulativesum", "座標圧縮 coordinatecompression compress",
    "トライ木 trie", "平衡二分探索木 bbst", "スプレー木 splaytree splay",
    "ダイクストラ ダイクストラ法 dijkstra", "ベルマンフォード bellmanford",
    "最短路 最短経路 最短距離 shortestpath dijkstra bellmanford",
    "ワーシャルフロイド フロイドワーシャル floydwarshall warshallfloyd",
    "幅優先探索 bfs breadthfirstsearch", "深さ優先探索 dfs depthfirstsearch",
    "クラスカル kruskal", "プリム法 prim", "最小全域木 mst minimumspanningtree kruskal prim",
    "ディニック dinic", "フォードファルカーソン fordfulkerson", "最大流 最大フロー maxflow maximumflow dinic fordfulkerson",
    "最小費用流 最小費用フロー mincostflow mcf mcmf minimumcostflow",
    "強連結成分分解 強連結成分 scc stronglyconnectedcomponents",
    "二部マッチング bipartitematching", "2sat twosat twosatisfiability",
    "最小共通祖先 lca lowestcommonancestor", "重心分解 centroiddecomposition",
    "重軽分解 hl分解 hld heavyLightDecomposition hldecomp",
    "全方位木dp rerooting reroot", "木の直径 treediameter diameter", "オイラーツアー eulertour",
    "畳み込み 畳込み convolution", "高速フーリエ変換 fft fastfouriertransform",
    "数論変換 ntt numbertheoretictransform", "形式的冪級数 形式的べき級数 fps formalpowerseries",
    "剰余整数 modint mint", "二項係数 組合せ 組み合わせ binomial combination combinatorics ncr",
    "素数判定 isprime primality millerrabin", "素因数分解 factorize factorization primefactor",
    "中国剰余定理 中国人剰余定理 crt chineseremaindertheorem",
    "行列 matrix", "行列式 determinant matrixdet", "多項式 polynomial",
    "接尾辞配列 suffixarray", "接尾辞オートマトン suffixautomaton",
    "ローリングハッシュ rollinghash", "回文 palindrome manacher", "文字列 string",
    "zアルゴリズム zalgorithm zfunction", "アホコラ ahoCorasick",
    "桁dp digitdp", "ナップサック knapsack", "最長増加部分列 lis longestincreasingsubsequence",
    "最長共通部分列 lcs longestcommonsubsequence", "編集距離 editdistance levenshtein",
    "計算幾何 幾何 geometry", "凸包 convexhull", "最近点対 closestpair",
    "cht convexhulltrick", "リカオ木 lichaotree lichao", "動的計画法 dp dynamicprogramming",
    "グラフ graph", "データ構造 datastructure", "乱数 random", "高速入出力 fastio",
];

const compact = text => text.normalize("NFKC").toLowerCase().replace(/[^\p{L}\p{N}]/gu, "");
const aliases = new Map();
for (const group of variants) {
    const names = group.split(" ").map(compact);
    // More specific names (e.g. Dijkstra) take precedence over later, broader groups.
    for (const name of names) {
        if (!aliases.has(name)) aliases.set(name, names);
    }
}

function queryGroups(query) {
    const words = query.trim().normalize("NFKC").split(/\s+/).map(compact).filter(Boolean);
    const groups = [];
    for (let i = 0; i < words.length;) {
        // Match multi-word algorithm names before applying AND to the remaining terms.
        let end = Math.min(words.length, i + 5);
        while (end > i + 1 && !aliases.has(words.slice(i, end).join(""))) --end;
        const key = words.slice(i, end).join("");
        groups.push(aliases.get(key) || [key]);
        i = end;
    }
    return groups;
}

function createSearch(catalog, index) {
    const libraries = catalog.map(lib => {
        const data = index[lib.repo];
        if (data?.rev !== lib.rev || data.root !== (lib.root || "")) {
            throw new Error("Outdated index for " + lib.repo);
        }
        const files = data.paths.map(path => {
            const base = path.split("/").pop().replace(/\.[^.]+$/, "");
            return {path, name: compact(base), full: compact(path)};
        });
        return {lib, files, repo: compact(lib.repo), summary: compact(lib.summary)};
    });

    return query => {
        const groups = queryGroups(query);
        if (!groups.length) return libraries.map(({lib, files}) => ({lib, files, score: 0}));
        const results = [];
        for (const {lib, files, repo, summary} of libraries) {
            const terms = groups.filter(names => !names.some(key => repo.includes(key)));
            if (!terms.length) {
                results.push({lib, files, score: 16});
                continue;
            }
            const hits = [];
            for (const file of files) {
                let score = 0;
                for (const group of terms) {
                    let best = 0;
                    for (const key of group) {
                        if (file.name === key) { best = 10; break; }
                        if (file.name.includes(key)) best = Math.max(best, 5);
                        else if (file.full.includes(key)) best = Math.max(best, 2);
                    }
                    if (!best) { score = 0; break; }
                    score += best;
                }
                if (score) hits.push({path: file.path, score});
            }
            if (hits.length) {
                hits.sort((a, b) => b.score - a.score || a.path.length - b.path.length);
                results.push({lib, files: hits, score: hits[0].score / terms.length});
            } else if (terms.every(group => group.some(key => summary.includes(key)))) {
                results.push({lib, files: [], score: 1});
            }
        }
        return results.sort((a, b) => b.score - a.score);
    };
}

function filterByLicense(matches, selected) {
    return selected.length ? matches.filter(({lib}) => selected.includes(lib.license)) : matches;
}

function githubFile(lib, path) {
    return "https://github.com/" + lib.repo + "/blob/" + lib.rev + "/" +
        path.split("/").map(encodeURIComponent).join("/");
}

function start(catalog, index) {
    const search = createSearch(catalog, index);
    const byId = id => document.getElementById(id);
    const query = byId("query");
    const list = byId("results");
    const more = byId("more");
    const filters = byId("filters");
    const form = query.form;
    const count = n => n.toLocaleString("ja-JP");
    const create = (name, text = "", cls = "") => {
        const node = document.createElement(name);
        node.textContent = text;
        node.className = cls;
        return node;
    };
    const icon = name => {
        const namespace = "http://www.w3.org/2000/svg";
        const svg = document.createElementNS(namespace, "svg");
        const use = document.createElementNS(namespace, "use");
        use.setAttribute("href", "#" + name);
        svg.setAttribute("aria-hidden", "true");
        svg.append(use);
        return svg;
    };
    const link = (url, label, cls) => {
        const a = create("a", label, cls);
        a.href = url;
        a.target = "_blank";
        a.rel = "noopener noreferrer";
        return a;
    };
    const action = (text, handler) => {
        const button = create("button", text, "text-button");
        button.type = "button";
        button.addEventListener("click", handler);
        return button;
    };

    const custom = ["独自の利用条件", "ファイル別・一部のみ"];
    const first = ["CC0-1.0", "Unlicense", "MIT", "不明", ...custom, "競技利用禁止"];
    const other = [...new Set(catalog.map(lib => lib.license))].filter(l => !first.includes(l)).sort();
    const options = new Map();
    const extra = create("details");
    extra.append(create("summary", "その他のライセンス"));
    for (const license of first.concat(other)) {
        const label = create("label");
        const box = create("input");
        box.type = "checkbox";
        box.value = license;
        const tally = create("small");
        label.append(box, create("span", license), tally);
        options.set(license, {box, tally});
        (other.includes(license) ? extra : byId("options")).append(label);
    }
    byId("options").append(extra);
    const mobile = matchMedia("(max-width: 780px)");
    filters.open = !mobile.matches;
    mobile.addEventListener("change", () => { filters.open = !mobile.matches; });

    function renderLibrary({lib, files, score}) {
        const card = create("article");
        const row = create("div", "", "row");
        const heading = create("h2");
        const repo = "https://github.com/" + lib.repo;
        const title = link(repo, "");
        title.append(icon("repo"), create("span", lib.repo), icon("external"));
        heading.append(title);
        const resolve = path => path.startsWith("https://") ? path : githubFile(lib, path);
        const badge = lib.terms ? link(resolve(lib.terms), lib.license, "badge")
            : create("span", lib.license, "badge");
        if (lib.terms) badge.title = "利用条件を開く";
        const restricted = lib.license === "競技利用禁止";
        if (lib.license === "不明") badge.dataset.status = "unknown";
        else if (restricted) badge.dataset.status = "restricted";
        else if (custom.includes(lib.license)) badge.dataset.status = "custom";
        row.append(heading, badge);
        card.append(row, create("p", lib.summary));
        if (lib.note) card.append(create("p", lib.note, restricted ? "warning" : "note"));
        const actions = create("div", "", "actions");
        const paths = create("ul", "", "files");
        let shown = 0;
        const showPaths = n => {
            const next = Math.min(shown + n, files.length);
            for (; shown < next; ++shown) {
                const {path} = files[shown];
                const file = link(githubFile(lib, path), "", "path");
                const split = path.lastIndexOf("/") + 1;
                const name = create("span", path.slice(0, split));
                name.append(create("b", path.slice(split)));
                file.append(icon("file"), name, icon("external"));
                const li = create("li");
                li.append(file);
                paths.append(li);
            }
            paths.hidden = !shown;
            toggle.hidden = shown === files.length;
            toggle.textContent = shown ? "さらに表示（残り " + count(files.length - shown) + " 件）"
                : "ファイル一覧（" + count(files.length) + " 件）";
        };
        const toggle = action("", () => showPaths(20));
        if (files.length) {
            actions.append(toggle);
            showPaths(score > 0 && score < 16 ? 3 : 0);
        } else {
            paths.hidden = true;
            actions.append(create("span", "概要に一致"));
        }
        actions.append(link(repo, "GitHub ↗"));
        if (lib.docs) actions.append(link(lib.docs, "ドキュメント ↗"));
        if (lib.details) actions.append(link(resolve(lib.details), "利用上の注意 ↗"));
        card.append(paths, actions);
        return card;
    }

    let hits, timer;
    function appendResults() {
        const start = list.childElementCount;
        for (const hit of hits.slice(start, start + 12)) list.append(renderLibrary(hit));
        const left = hits.length - list.childElementCount;
        more.hidden = left <= 0;
        more.textContent = "さらに表示（残り " + count(left) + " 件）";
    }
    function update() {
        clearTimeout(timer);
        const matches = search(query.value);
        const selected = [...options].filter(([, opt]) => opt.box.checked).map(([name]) => name);
        const totals = new Map();
        for (const {lib} of matches) totals.set(lib.license, (totals.get(lib.license) || 0) + 1);
        for (const [license, {tally}] of options) tally.textContent = totals.get(license) || 0;
        byId("selected").textContent = selected.length ? "（" + selected.length + " 件選択）" : "";
        byId("reset-filters").hidden = !selected.length;
        byId("reset-all").hidden = !selected.length && !query.value;
        hits = filterByLicense(matches, selected);
        const files = hits.reduce((sum, hit) => sum + hit.files.length, 0);
        byId("count").textContent = count(hits.length) + " ライブラリ · " + count(files) + " ファイル";
        list.replaceChildren();
        appendResults();
        if (!hits.length) {
            list.append(create("p", "該当するライブラリがありません。検索語かライセンスを変更してください。", "empty"));
        }
        const params = new URLSearchParams();
        if (query.value.trim()) params.set("q", query.value.trim());
        for (const license of selected) params.append("license", license);
        if (location.protocol === "https:" || location.protocol === "http:") {
            history.replaceState(null, "", location.pathname + (params.toString() ? "?" + params : ""));
        }
    }
    function clear(alsoQuery) {
        for (const {box} of options.values()) box.checked = false;
        if (alsoQuery) query.value = "";
        update();
        query.focus();
    }

    const params = new URLSearchParams(location.search);
    query.value = (params.get("q") || "").slice(0, query.maxLength);
    for (const value of params.getAll("license")) {
        if (options.has(value)) options.get(value).box.checked = true;
        if (other.includes(value)) extra.open = true;
    }
    more.addEventListener("click", appendResults);
    form.addEventListener("submit", event => { event.preventDefault(); update(); });
    query.addEventListener("input", event => {
        clearTimeout(timer);
        if (!event.isComposing) timer = setTimeout(update, 120);
    });
    query.addEventListener("compositionend", update);
    byId("options").addEventListener("change", update);
    byId("reset-filters").addEventListener("click", () => clear(false));
    byId("reset-all").addEventListener("click", () => clear(true));
    for (const button of byId("examples").querySelectorAll("button")) {
        button.addEventListener("click", () => {
            query.value = button.textContent;
            update();
            query.focus();
        });
    }
    byId("coverage").textContent = "2026年12月26日収録 · " + catalog.length + " ライブラリ";
    update();
    document.querySelector(".workspace").hidden = false;
    byId("loading").hidden = true;
}

if (typeof module !== "undefined") {
    module.exports = {createSearch, filterByLicense, githubFile};
} else {
    try {
        start(window.crossLibraryCatalog, window.crossLibraryPaths);
    } catch (error) {
        document.getElementById("loading").textContent = "検索データを読み込めませんでした。ページを再読み込みしてください。";
        console.error(error);
    }
}
