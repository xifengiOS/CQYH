"""Build Wolong client tables from the matching WS-20261221-Bicheng files."""
from pathlib import Path
from hashlib import sha256
import json,sys

def checked(data,expected,name):
    if sha256(data).hexdigest()!=expected:
        raise ValueError('Table mismatch: '+name)
    return data

def prepare(src,dst):
    files={}
    for name,(old,new,changed,tail) in json.loads(Path(__file__).with_name("rows.json").read_text("utf8")).items():
        data=checked((src/name).read_bytes(),old,name)
        lines=data.decode('utf-16').splitlines(keepends=True)
        for index,line in changed.items():
            lines[int(index)]=line
        files[name]=checked((''.join(lines+tail)).encode('utf-16'),new,name)
    dst.mkdir(parents=True,exist_ok=False)
    for name,data in files.items():
        (dst/name).write_bytes(data)
    print('Verified',len(files),'tables')

if __name__=='__main__':
    prepare(Path(sys.argv[1]),Path(sys.argv[2]))
