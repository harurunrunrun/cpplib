#!/usr/bin/env python3
# competitive-verifier: DISPLAY hidden

import runpy
from pathlib import Path

# The distance-only driver has the same input and output as Dijkstra.
runpy.run_path(
    str(Path(__file__).resolve().parents[1] / "dijkstra" / "generator.py"),
    run_name="__main__",
)
