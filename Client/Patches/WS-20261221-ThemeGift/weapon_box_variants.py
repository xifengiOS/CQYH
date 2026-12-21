"""Sync the V9.8.11 box and potion cooldowns after updating the primary client table."""
from pathlib import Path
import sys
from potion600 import update


def rows(data):
    return [line.split('\t') for line in data.decode('utf-16').splitlines()]


def prepare(root):
    src = root / 'base'
    main = (src / 'item.txt').read_bytes()
    table = rows(main)
    header, box = table[0], table[-1]
    assert box[:2] == ['1510117', '武器精粹盒'] and len(box) == len(header)
    assert update(main) == main
    for suffix in ('classic', 'green', 'green2', 'fast'):
        name = f'item_{suffix}.txt'
        data = (src / name).read_bytes()
        original = rows(data)
        assert original[0] == header and not any(r[0] == '1510117' for r in original)
        text = update(data).decode('utf-16')
        assert text.endswith('\n')
        newline = '\r\n' if text.endswith('\r\n') else '\n'
        result = (text + '\t'.join(box) + newline).encode('utf-16')
        changed = rows(result)
        assert update(result) == result and changed[-1] == box
        assert {a[0] for a, b in zip(original, changed) if a != b} == {'351', '352', '353', '354'}
        (root / 'edit' / name).write_bytes(result)


if __name__ == '__main__':
    prepare(Path(sys.argv[1]))
