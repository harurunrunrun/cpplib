// Explicit semantic analysis: each bilingual library page is a concept.
"use strict";

function createLibrarySearch(rows) {
    const stop = new Set("a an and are by for from how in is of on or the to with".split(" "));
    const normalize = text => text.normalize("NFKC").toLowerCase()
        .replace(/\ba(?:\*|スター|[-_ ]star\b)/g, "astar")
        .replace(/0\s*(?:か|または|or|[-–])\s*1(?!\d)|\bzero or one\b/g, " zeroone ");
    const key = text => normalize(text).replace(/\.hpp$/, "").replace(/[^\p{L}\p{N}]/gu, "");

    function terms(text) {
        const result = new Set();
        const runs = normalize(text)
            .replace(/非負/g, "非負 ")
            .replace(/k\s*番目に小さ[いな]?|小さい(?:方|ほう)?から\s*k\s*番目/g, " kth smallest ")
            .match(/[a-z0-9]+|[一-龯々ぁ-ゖァ-ヶー]+/gu) || [];
        for (const run of runs) {
            if (/^[a-z0-9]/.test(run)) {
                if (run.length > 1 && !stop.has(run)) {
                    result.add(run.length < 5 ? run : run.replace(/ies$/, "y").replace(/([^s])s$/, "$1"));
                }
            } else {
                // Overlapping pairs work without a Japanese dictionary or spaces.
                for (let i = 1; i < run.length; ++i) {
                    const pair = run.slice(i - 1, i + 1);
                    if (!/^[ぁ-ゖ]{2}$/.test(pair)) result.add(pair);
                }
            }
        }
        return result;
    }

    const postings = new Map();
    const documents = rows.map((row, id) => {
        const name = row.title.split(" [")[0];
        const stem = row.path.split("/").pop();
        const vector = new Map();
        function add(text, weight) {
            for (const term of terms(text)) {
                vector.set(term, Math.max(vector.get(term) || 0, weight));
            }
        }
        add(name + " " + stem, 3);
        add(row.aliases, 2.4);
        add(row.summary, 1.5);
        add(row.title + " " + row.api, 1);
        add(row.path.slice(4, -4), 0.6);
        for (const term of vector.keys()) {
            if (!postings.has(term)) postings.set(term, []);
            postings.get(term).push(id);
        }
        const tags = Array.from(row.title.matchAll(/\[([^\]]+)\]/g), m => key(m[1]));
        const titles = name.split(/[()（）]/);
        const names = [stem, row.path, ...titles].map(key);
        const acronyms = row.aliases.match(/\b(?:[A-Z]{2,}\b|[A-Z]\*)/g) || [];
        names.push(...acronyms.map(key));
        for (const part of titles) {
            if (part.endsWith("法")) names.push(key(part.slice(0, -1)));
        }
        const symbols = row.api.split(" ").map(key);
        return {row, vector, tags, names, symbols};
    });

    function unitVector(vector) {
        let norm = 0;
        for (const [term, weight] of vector) {
            const count = postings.get(term).length;
            const value = weight * Math.log(1 + rows.length / count);
            vector.set(term, value);
            norm += value * value;
        }
        norm = Math.sqrt(norm);
        for (const [term, value] of vector) vector.set(term, value / norm);
        return vector;
    }
    for (const doc of documents) unitVector(doc.vector);

    // Project onto the document vectors by sparse cosine products.
    function project(vector) {
        const scores = new Float64Array(rows.length);
        for (const [term, value] of vector) {
            for (const id of postings.get(term)) {
                scores[id] += value * documents[id].vector.get(term);
            }
        }
        return scores;
    }

    return function search(query) {
        const needle = key(query);
        if (!needle) return [];
        const vector = new Map();
        for (const term of terms(query)) {
            if (postings.has(term)) vector.set(term, 1);
        }
        const direct = project(unitVector(vector));
        // Reward coverage of a multi-term query even for long explanations.
        const coverage = new Float64Array(rows.length);
        if (vector.size > 1) {
            for (const [term, weight] of vector) {
                for (const id of postings.get(term)) coverage[id] += weight * weight;
            }
        }

        // Compare query and document concept vectors in the eight strongest
        // dimensions. This lets related pages match without a literal hit.
        // Sum the weighted concepts first to avoid a dense page-by-page matrix.
        const strongest = Array.from(direct.keys()).filter(i => direct[i] > 0)
            .sort((a, b) => direct[b] - direct[a]).slice(0, 8);
        const context = new Map();
        for (const id of strongest) {
            for (const [term, value] of documents[id].vector) {
                context.set(term, (context.get(term) || 0) + direct[id] * value);
            }
        }
        const related = project(context);
        const peak = related.reduce((a, b) => Math.max(a, b), 0);
        const scale = peak ? direct[strongest[0]] / peak : 0;
        const results = [];
        for (const [id, doc] of documents.entries()) {
            let score = 0.6 * direct[id] + 0.4 * scale * related[id] + 0.5 * coverage[id];
            if (doc.names.includes(needle)) score += 3;
            else if (doc.tags.includes(needle) || doc.symbols.includes(needle)) score += 2;
            else if (needle.length >= 2 && doc.names.slice(2).some(name => name.includes(needle))) score += 0.4;
            else if (needle.length === 1 && /[一-龯]/.test(needle)
                     && (doc.row.summary + doc.row.aliases).includes(needle)) score += 0.2;
            if (score > 0) results.push({row: doc.row, score});
        }
        results.sort((a, b) => b.score - a.score);
        return results.filter(hit => hit.score >= Math.min(0.15, results[0].score * 0.15));
    };
}

function setupLibrarySearch(root) {
    const input = root.querySelector("input");
    const list = root.querySelector("ol");
    const status = root.querySelector('[role="status"]');
    const more = root.querySelector(".search-more");
    let search, loading = false, timer;
    let hits = [];

    function showMore() {
        const start = list.childElementCount;
        for (const {row} of hits.slice(start, start + 8)) {
            const item = document.createElement("li");
            const link = document.createElement("a");
            link.href = row.path + ".html";
            for (const [tag, text] of [["strong", row.title.split(" [")[0]],
                                      ["span", row.summary], ["small", row.path]]) {
                const el = document.createElement(tag);
                el.textContent = text;
                link.append(el);
            }
            item.append(link);
            list.append(item);
        }
        more.hidden = list.childElementCount === hits.length;
        status.textContent = hits.length
            ? "関連度順に " + list.childElementCount + " 件を表示"
            : "該当する項目がありません。別の言葉で検索してください。";
    }

    function update() {
        clearTimeout(timer);
        timer = null;
        list.replaceChildren();
        more.hidden = true;
        status.textContent = "";
        const query = input.value.trim();
        if (!query) return;
        if (search) {
            hits = search(query);
            showMore();
            return;
        }

        // Load the corpus only when a visitor actually searches.
        status.textContent = "検索データを読み込んでいます…";
        if (loading) return;
        loading = true;
        const script = document.createElement("script");
        script.src = "assets/js/cpplib-index.js";
        script.onload = () => {
            search = createLibrarySearch(window.cpplibSearchIndex);
            update();
        };
        script.onerror = () => {
            loading = false;
            if (input.value.trim()) status.textContent = "検索データを読み込めませんでした。入力し直すと再試行します。";
        };
        document.head.append(script);
    }

    root.hidden = false;
    input.addEventListener("input", event => {
        clearTimeout(timer);
        if (!event.isComposing) timer = setTimeout(update, 100);
    });
    input.addEventListener("compositionend", update);
    input.addEventListener("keydown", event => {
        if (event.isComposing || event.keyCode === 229) return;
        if (event.key === "Escape") {
            input.value = "";
            update();
        } else if (event.key === "Enter" || event.key === "ArrowDown") {
            event.preventDefault();
            if (timer) update();
            const first = list.querySelector("a");
            if (first && event.key === "Enter") first.click();
            else if (first) first.focus();
        }
    });
    for (const button of root.querySelectorAll(".search-examples button")) {
        button.addEventListener("click", () => {
            input.value = button.textContent;
            input.focus();
            update();
        });
    }
    more.addEventListener("click", () => {
        const next = list.childElementCount;
        showMore();
        list.children[next].firstChild.focus();
    });
    if (input.value) update();
}

if (typeof module !== "undefined") module.exports = createLibrarySearch;
else setupLibrarySearch(document.getElementById("library-search"));
