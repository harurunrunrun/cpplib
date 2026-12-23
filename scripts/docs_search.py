"""Create a browser-readable search corpus from the visible library pages."""

from __future__ import annotations

import json
import re
from collections.abc import Iterable
from pathlib import Path, PurePosixPath
from typing import Any


DOCS = Path(__file__).resolve().parents[1] / "docs"
ALIASES = Path(__file__).with_name("docs_search_aliases.json")
SEARCH_ASSET = "assets/js/cpplib-index.js"


def overview(body: str) -> str:
    # Prefer the introduction. Some pages start with an overview heading.
    body = re.sub(r"^~~~.*?^~~~|^```.*?^```", "", body, flags=re.M | re.S)
    body = re.sub(r"^#+[^\n]*\n", "", body, flags=re.M)
    first = re.split(r"\n\s*\n", body.strip(), maxsplit=1)[0]
    first = re.sub(r"\[([^\]]+)\]\([^)]+\)", r"\1", first)
    first = " ".join(first.replace("`", "").replace("**", "").split())
    return first if len(first) <= 180 else first[:179] + "…"


def search_index(pages: Iterable[dict[str, Any]], docs: Path = DOCS) -> str:
    aliases = json.loads(ALIASES.read_text(encoding="utf-8"))
    rows = []
    for page in sorted(pages, key=lambda page: page["path"]):
        path = PurePosixPath(page["path"])
        if path.parts[:1] != ("src",) or path.suffix != ".hpp" or ".." in path.parts:
            continue
        # check_docs_coverage.py enforces the mirrored docs/ and src/ layout.
        source = docs / path.relative_to("src").with_suffix(".md")
        markdown = source.read_text(encoding="utf-8-sig")
        body = re.sub(r"\A---\n.*?\n---\n", "", markdown, count=1, flags=re.S)
        # Include public C++ identifiers even when they differ from the file name.
        api = re.findall(r"\b([A-Za-z]\w{2,})\(", body, re.ASCII)
        names = [name for name in dict.fromkeys(api) if "_" in name or name[0].isupper()]
        rows.append({
            "path": path.as_posix(),
            "title": page.get("title") or path.stem,
            "summary": overview(body),
            "api": " ".join(names[:20]),
            "aliases": aliases.get(path.stem, ""),
        })

    # A classic script also works when opening the generated site via file://.
    data = json.dumps(rows, ensure_ascii=False, separators=(",", ":"))
    return "window.cpplibSearchIndex=" + data.replace("<", "\\u003c") + ";\n"
