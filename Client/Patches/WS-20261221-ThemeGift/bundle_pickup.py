"""Repack a local acceptance copy. Inputs are the pickup workspace and the unchanged v2 launcher tree."""
from pathlib import Path
from zipfile import ZipFile,ZIP_STORED
import sys,json,hashlib
root,src=map(Path,sys.argv[1:])
src=src/'SwvenAdapter'
dest=root/'launcher/SwvenAdapter'
assert src.resolve()!=dest.resolve()
def sha(buf):return hashlib.sha256(buf).hexdigest().upper()
config='patches/MMOGame/Config/00000.pak'
manifest='bootstrap.manifest.json'
data=json.loads((src/manifest).read_text('utf-8-sig'))
assert (root/'scene.sha').read_text().strip()=='47EAFCFBEDA759BA75543D851D99985C2E6CD058B52310C95EC27AB4E3EA69B0'
with ZipFile(src/'bootstrap.zip') as old, ZipFile(dest/'bootstrap.zip','w',compression=ZIP_STORED) as out:
    assert len(data['Files'])==len(old.namelist())==131
    for item in data['Files']:
        name=item['Path']
        buf=old.read(name)
        assert sha(buf)==item['Sha256'] and len(buf)==item['Length']
        if name==config:
            assert buf==(root/'before/00000.pak').read_bytes()
            buf=(root/'00000.pak').read_bytes()
            item.update(Length=len(buf),Sha256=sha(buf))
        out.writestr(name,buf)
(dest/manifest).write_text(json.dumps(data,indent=2),'utf8')
with ZipFile(src/'bootstrap.zip') as a,ZipFile(dest/'bootstrap.zip') as b:
    assert [k for k in a.namelist() if a.read(k)!=b.read(k)]==[config]
    assert all(sha(b.read(i['Path']))==i['Sha256'] and len(b.read(i['Path']))==i['Length'] for i in data['Files'])
print("PASS 131 assets checked, only configuration changed")
