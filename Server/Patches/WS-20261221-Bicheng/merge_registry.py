"""Merge additional equipment IDs into a new gateway registry without dropping local templates."""
from pathlib import Path
import sys

def main(source, output):
    rows = Path(__file__).with_name("recipes.tsv").read_text(encoding="utf-8").splitlines()
    ids = {int(line.split("\t")[3]) for line in rows}
    if len(rows) != 105 or len(ids) != 105:
        raise ValueError("Expected 105 distinct recipes")
    existing = {int(i) for i in source.read_text(encoding="utf-8-sig").split()}
    if not existing:
        raise ValueError("Empty original registry")
    with output.open("xb") as dest:
        for item in sorted(ids | existing):
            dest.write(f"{item}\n".encode("ascii"))
    print(f"Added {len(ids - existing)} equipment IDs")

if __name__ == "__main__":
    main(*map(Path, sys.argv[1:]))
