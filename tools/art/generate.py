"""Generate all pre-rendered game art into art/ (PNGs plus art/manifest.json).

Run from the project root:
    python3 tools/art/generate.py      # draw the art (needs Pillow and numpy)
    python3 tools/art/png2header.py    # convert it to include/art/*.h

To use hand-drawn art instead, edit or replace a PNG in art/ and run only
png2header.py. Running generate.py again overwrites the PNGs it makes.
"""
import importlib
import os
import sys
from concurrent.futures import ProcessPoolExecutor

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import draw  # noqa: E402

MODULES = ["chars", "scenes", "roadtrip", "nova", "trucks", "hungry"]


def run(name):
    """Draws one module's art in its own process and returns its manifest entries."""
    draw.manifest.clear()
    importlib.import_module(name).generate()
    return dict(draw.manifest)


if __name__ == "__main__":
    with ProcessPoolExecutor(min(len(MODULES), os.cpu_count() or 1)) as pool:
        parts = list(pool.map(run, MODULES))
    for part in parts:
        for group, entries in part.items():
            draw.manifest.setdefault(group, []).extend(entries)
    draw.write_manifest()
    print("Art written to art/")
