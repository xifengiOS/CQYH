"""Set the same single-item and group cooldown in the three distinct item tables.
All inputs must be backed up before calling. Preserve every unrelated byte, including stack sizes.
"""
from pathlib import Path
import sys
targets={'351':'太阳水','352':'强效太阳水','353':'疗伤药','354':'万年雪霜'}
def update(buf):
    enc='utf-16' if buf.startswith(b'\xff\xfe') else 'utf-8-sig' if buf.startswith(b'\xef\xbb\xbf') else 'utf-8'
    lines=buf.decode(enc).splitlines(keepends=True)
    header=lines[0].rstrip('\r\n').split('\t')
    a,b=[header.index(x) for x in ['SelfCoolDown','GroupCoolDown']]
    seen=set()
    for i,line in enumerate(lines):
        text=line.rstrip('\r\n')
        fields=text.split('\t')
        key=fields[0]
        if key not in targets: continue
        assert key not in seen and fields[1]==targets[key] and fields[3]=='ITEMSUBTYPE_USABLE_POTION'
        assert (fields[a],fields[b]) in [('0','103-300;'),('1000','103-1000;'),('600','103-600;')]
        fields[a],fields[b]='600','103-600;'
        lines[i]='\t'.join(fields)+line[len(text):]
        seen.add(key)
    assert seen==targets.keys()
    return ''.join(lines).encode(enc)
if __name__=='__main__':
    for name in sys.argv[1:]:
        src=Path(name)
        result=update(src.read_bytes())
        assert update(result)==result
        out=src.with_suffix('.600.txt')
        out.write_bytes(result)
        print(out.name,'OK')
