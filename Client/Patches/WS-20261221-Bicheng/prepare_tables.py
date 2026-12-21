"""Append only the audited rows to the matching eleven UTF-16 client tables."""
from pathlib import Path
import hashlib
import json
import sys

def main(source, output):
    tables = json.loads(Path(__file__).with_name("rows.json").read_text(encoding="utf-8"))
    if len(tables) != 11:
        raise ValueError("Incomplete client patch")
    staged = {}
    for name, (before, after, extra) in tables.items():
        original = (source / name).read_bytes()
        if hashlib.sha256(original).hexdigest() != before:
            raise ValueError(f"Unexpected baseline for {name}. Compare headers and IDs before merging.")
        data = original + extra.encode("utf-16-le")
        if hashlib.sha256(data).hexdigest() != after:
            raise ValueError(f"Invalid result for {name}")
        staged[name] = data
    output.mkdir(parents=True, exist_ok=False)
    for name, data in staged.items():
        (output / name).write_bytes(data)

if __name__ == "__main__":
    main(*map(Path, sys.argv[1:]))
