// Explicit semantic analysis: each bilingual library page is a concept.
"use strict";

// Edit distance with adjacent transpositions, e.g. "dijsktra" → "dijkstra".
function spellingDistance(a, b, limit) {
    let previous = Array.from({length: b.length + 1}, (_, j) => j);
    let older = [];
    let current = [];
    for (let i = 1; i <= a.length; ++i) {
        current[0] = i;
        let best = i;
        for (let j = 1; j <= b.length; ++j) {
            current[j] = Math.min(previous[j] + 1, current[j - 1] + 1,
                previous[j - 1] + Number(a[i - 1] !== b[j - 1]));
            if (i > 1 && j > 1 && a[i - 1] === b[j - 2] && a[i - 2] === b[j - 1]) {
                current[j] = Math.min(current[j], older[j - 2] + 1);
            }
            best = Math.min(best, current[j]);
        }
        if (best > limit) return limit + 1;
        [older, previous, current] = [previous, current, older];
    }
    return previous[b.length];
}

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
    const spellings = new Map();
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
        const labels = Array.from(row.title.matchAll(/\[([^\]]+)\]/g), m => m[1]);
        const tags = labels.map(key);
        const titles = name.split(/[()（）]/).map(part => part.trim()).filter(Boolean);
        const names = [stem, row.path, ...titles].map(key);
        const acronyms = row.aliases.match(/\b(?:[A-Z]{2,}\b|[A-Z]\*)/g) || [];
        names.push(...acronyms.map(key));
        for (const part of titles) {
            if (part.endsWith("法")) names.push(key(part.slice(0, -1)));
        }
        const api = row.api.split(" ");
        const symbols = api.map(key);
        for (const label of [stem.slice(0, -4), ...acronyms, ...labels, ...api]) {
            const word = key(label);
            if (word.length >= 3 && !spellings.has(word)) spellings.set(word, label);
        }
        // Prefer a readable title over a filename or identifier with the same key.
        for (const title of titles) spellings.set(key(title), title);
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

    function search(query) {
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
    }

    search.suggest = query => {
        const needle = key(query);
        if (needle.length < 3 || needle.length > 48) return [];
        if (postings.has(needle) || spellings.has(needle) || spellings.has(needle + "法")) return [];
        const limit = needle.length < 6 ? 1 : 2;
        const candidates = [];
        for (const [word, label] of spellings) {
            if (Math.abs(word.length - needle.length) > limit) continue;
            const distance = spellingDistance(needle, word, limit);
            if (distance <= limit) candidates.push({label, distance});
        }
        candidates.sort((a, b) => a.distance - b.distance || a.label.length - b.label.length);
        return candidates.slice(0, 3).map(candidate => candidate.label);
    };
    return search;
}

function setupLibrarySearch(root) {
    const input = root.querySelector("input");
    const list = root.querySelector("ol");
    const status = root.querySelector('[role="status"]');
    const suggestions = root.querySelector("#library-suggestions");
    let search, loading = false, timer;
    let hits = [];

    // Observe the last result, never a separate control that can steal focus.
    const observer = "IntersectionObserver" in window ? new IntersectionObserver(entries => {
        if (entries.some(entry => entry.isIntersecting && entry.target === list.lastElementChild)) {
            appendResults();
        }
    }, {rootMargin: "0px 0px 180px"}) : null;

    function appendResults() {
        observer?.disconnect();
        const start = list.childElementCount;
        for (const {row} of hits.slice(start, observer ? start + 8 : hits.length)) {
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
        if (list.childElementCount < hits.length) observer?.observe(list.lastElementChild);
    }

    function suggest(query) {
        const labels = search.suggest(query);
        if (!labels.length) return;
        suggestions.append("もしかして？");
        for (const label of labels) {
            const button = document.createElement("button");
            button.type = "button";
            button.textContent = label;
            button.addEventListener("click", () => {
                input.value = label;
                input.focus();
                update();
            });
            suggestions.append(button);
        }
    }

    function update() {
        clearTimeout(timer);
        timer = null;
        observer?.disconnect();
        hits = [];
        list.replaceChildren();
        suggestions.replaceChildren();
        status.textContent = "";
        const query = input.value.trim();
        if (!query) return;
        if (search) {
            hits = search(query);
            suggest(query);
            status.textContent = hits.length
                ? "検索結果 " + hits.length + " 件（関連度順）"
                : "該当する項目がありません。";
            appendResults();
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
    root.querySelector("form").addEventListener("submit", event => {
        event.preventDefault();
        update();
    });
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
        } else if (event.key === "ArrowDown") {
            event.preventDefault();
            if (timer) update();
            list.querySelector("a")?.focus();
        }
    });
    if (input.value) update();
}

if (typeof module !== "undefined") module.exports = createLibrarySearch;
else setupLibrarySearch(document.getElementById("library-search"));
