"""Prepare the two UI variants for the pickup acceptance build, preserving original bytes."""
import sys, hashlib
from pathlib import Path
root=Path(sys.argv[1])
basehash='DDA3E3E747984B11A87E8337E31DF9F5D2029C268541F4BAA2EDECFFD7AED116'
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest().upper()
if sha(root/'before/00000.pak')!=basehash: raise ValueError("different baseline")
for name in ['DefaultUI.ini','DefaultUIHD.ini']:
    original=(root/'base'/name).read_bytes()
    key=b'+ViewData=(WidgetClass="MMOUIEquipGainHintBox",Priority=2,ViewName="EquipGainHintBox",SWFName="../UI_PopUpHintBox/PopUpHintBox.swf",DependantViews=())'
    new=key[:-1]+b',PreLoad=TRUE)'
    assert original.splitlines().count(key)==1 and original.count(b'WidgetClass="MMOUIEquipGainHintBox"')==1
    updated=original.replace(key,new)
    assert updated.replace(new,key)==original
    (root/'edit'/name).write_bytes(updated)
    print(name, new.decode())
# Only the exact previous release is eligible for this automatic migration.
path=root/'launcher/Wushuang.Launcher/src/SwvenBootstrap.cs'
s=path.read_bytes()
needle=b'var migrateEquipment = (current == "'
if basehash.encode() not in s:
    assert s.count(needle)==1
    s=s.replace(needle,needle+basehash.encode()+b'" || current == "')
    path.write_bytes(s)
assert needle+basehash.encode() in s and b'Digest(backup) != current' in s
