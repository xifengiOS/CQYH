import json,zipfile,hashlib,sys
from pathlib import Path
root=Path(sys.argv[1])
dst=Path(sys.argv[2])
patch='patches/theme-gift/UI_MsgBall.upk.entry'
item=(root/'UI_MsgBall.upk.entry').read_bytes()
name='bootstrap.manifest.json'
base=root/'before'
stock=(root/'stock.sha256').read_text().strip()
assert stock=='FB267334DB420B2D8C842886024D8BE8ED2A1DBB349A5A8C5945E3684FA4B37D'
manifest=json.loads((base/name).read_text('utf-8-sig'))
def sha(b):return hashlib.sha256(b).hexdigest().upper()
out=dst/'SwvenAdapter'
with zipfile.ZipFile(base/'bootstrap.zip') as z,zipfile.ZipFile(out/'bootstrap.zip','w') as f:
 assert len(z.namelist())==len(manifest['Files']) and patch not in z.namelist()
 for file in manifest['Files']:
  v=z.read(file['Path'])
  assert sha(v)==file['Sha256'] and len(v)==file['Length']
  f.writestr(file['Path'],v)
 f.writestr(patch,item)
manifest['Files'].append(dict(Path=patch,Sha256=sha(item),Length=len(item)))
(out/name).write_text(json.dumps(manifest,indent=2),'utf8')
cs=dst/'Wushuang.Launcher/src/SwvenBootstrap.cs'
data=(base/'SwvenBootstrap.cs').read_bytes()
assert data==cs.read_bytes()
mark=b'            ApplyVerifiedMemberGroup(root, cache, backups, entries, MinimapLayoutPatches,'
assert data.count(mark)==1
block=f'''            ApplyVerifiedMemberGroup(root, cache, backups, entries,
                new[] {{ ("{patch}", @"MMOContent\\08.UI\\UI_MsgBall.upk", "{stock}") }},
                "MMOGame/CookedPC/00042.pak", "主题礼包提醒", log, ct, requireKnown: true);
'''.encode()
if b'\r\n' in data:block=block.replace(b'\n',b'\r\n')
cs.write_bytes(data.replace(mark,block+mark))
