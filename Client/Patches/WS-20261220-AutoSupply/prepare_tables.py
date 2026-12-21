"""Prepare the five StringMap edits for the existing seven-class resource builder."""
from pathlib import Path
import argparse

NAMES = ("StringMap.txt", "StringMap_classic.txt", "StringMap_fast.txt",
         "StringMap_green.txt", "StringMap_green2.txt")
KEY = "MMOGame.GameSetting.ErrorInfo.AutoSupplyMapCannotUsed"
TEXT = "当前场景无法使用随身商店"


def update(data):
    if not data.startswith(b"\xff\xfe"):
        raise ValueError("expected UTF-16 LE with BOM")
    text = data.decode("utf-16-le")
    rows = text.splitlines(keepends=True)
    matches = [i for i, row in enumerate(rows) if row.startswith(KEY + "\t")]
    if len(matches) != 1:
        raise ValueError("expected exactly one auto-supply map warning")
    index = matches[0]
    prefix = f"{KEY}\t{TEXT}\t{TEXT}\t"
    if not rows[index].startswith(prefix):
        raise ValueError("unexpected warning text or already patched")
    if f"MMOGame.EasyShop.errNoAutho3\t{TEXT}\t" not in text:
        raise ValueError("manual shop warning missing")
    rows[index] = KEY + "\t\t\t" + rows[index][len(prefix):]
    return "".join(rows).encode("utf-16-le")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("destination", type=Path)
    args = parser.parse_args()
    changes = {name: update((args.source / name).read_bytes()) for name in NAMES}
    args.destination.mkdir(parents=True, exist_ok=False)
    for name, edited in changes.items():
        (args.destination / name).write_bytes(edited)
