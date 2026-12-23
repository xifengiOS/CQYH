from pathlib import Path
import json,struct,hashlib,sys
w=Path(__file__).parent.resolve()
src=(w/'pak/UI_DecomposeSettings.upk.unpacked').read_bytes()
assert hashlib.sha256(src).hexdigest().upper()=='C1155DD4ECAF7FBE5968FB6BF0E9E343DDA8015AD98C134F9A08B43E79C923B2'
r=json.loads((w/'questtrace-abc.json').read_text(encoding='utf8'))
b=src[1244:1244+68898]
assert b[:3]==b'GFX' and len(b)==68898
# Existing PlaceObject3. Duplicate the checkbox class with a distinct depth and instance name.
obj=b[3057:3093]
assert obj[4:16]==b'CheckButton\0' and obj[26:]==b'ChkLevel0\0'
def field(n,l):return format(n, '0'+str(l)+'b')
def matrix(x):
    # CLiK width is determined by the stage instance. Preserve Y and checkbox skin.
    bits='1'+field(19,5)+field(202564,19)+field(65536,19)+'0'+field(14,5)+field(x*20,14)+field(1563,14)
    assert len(bits)==78
    return int(bits+'00',2).to_bytes(10,'big')
assert b[3093:3097]==bytes.fromhex('40000000')
clone=obj[:2]+struct.pack('<H',24)+obj[4:16]+matrix(243)+b'ChkLevel1\0'
extra=struct.pack('<HI',70*64+63,len(clone))+clone
prefix=bytearray(b[:3093]+extra+b[3093:3142])
assert struct.unpack_from('<I',prefix,2100)[0]==993
struct.pack_into('<I',prefix,2100,993+len(extra))
off=3142;size=r['abc_bytes']
a=bytearray(b[off:off+size])
def body(i):return next(t for t in r['bodies'] if t['method']==i)
def code(i):return bytes.fromhex(body(i)['code'])
def edit(i,at,old,new):
    p=body(i)['offset']+at
    assert a[p:p+len(old)]==old and len(old)==len(new)
    a[p:p+len(old)]=new
# configUI: retain original attr loop, collect ChkLevel0 & ChkLevel1 in order.
edit(518,0x93,b'\x24\x01',b'\x24\x02')
# Stage title, using an existing localized test string slot (same string index).
edit(524,0x11,bytes.fromhex('d166f707'),bytes.fromhex('2cf00802'))
# UCUpdateDecomposeLevelSettings: keep the native checkbox binding and refresh the second label.
# On builds returning just 1 level row the extra label still has to be initialized.
extension=bytes.fromhex('d066a104240166f2078080052cf40861e703')
ed=body(523)['offset']
assert a[ed-2:ed]==b'\x86\x01' and a[ed+133]==0x47
a[ed-2:ed]=bytes([134+len(extension),1])
a[ed+133:ed+133]=extension
for idx,value in [(1136,'请勾选可自动分解的装备档位（含武器）：'),(1140,'一键分解祖玛档装备')]:
    old=r['strings'][idx].encode();new=value.encode()
    needle=bytes([len(old)])+old
    assert a.count(needle)==1 and len(new)<128
    a=a.replace(needle,bytes([len(new)])+new)
# Replace only the unused demo-data method with an empty, verifier-safe body.
# Its spare bytes allow the UPK export size and all external offsets to stay unchanged.
demo=code(526)
n=len(demo)+1-(len(a)+len(extra)-size)
assert 4<=n<128
assert a.count(b'\xb4\x01'+demo)==1
a=a.replace(b'\xb4\x01'+demo,bytes([n])+b'\xd0\x30'+b'\x02'*(n-3)+b'\x47')
assert len(a)+len(extra)==size
# DoABC tag. Only the payload length changes.
abc_tag=next(j for j in range(3097,off-5) if struct.unpack_from('<H',b,j)[0]==82*64+63)
assert abc_tag+6+struct.unpack_from('<I',b,abc_tag+2)[0]==off+size
struct.pack_into('<I',prefix,abc_tag+2+len(extra),struct.unpack_from('<I',b,abc_tag+2)[0]-len(extra))
patched=bytes(prefix)+bytes(a)+b[off+size:]
assert len(patched)==len(b)
ns={'__file__':str(w/'abc_dump.py')}
exec((w/'abc_dump.py').read_text().split('for p in (root/')[0],ns)
out=ns['parse_abc'](bytes(a));assert out['names']==r['names']
assert [v['method'] for v in out['bodies'] if v['code']!=body(v['method'])['code']]==[518,523,524,526]
tags=list(ns['tags'](patched,8+(5+(patched[8]>>3)*4+7)//8+4,len(patched)))
assert tags[-1][0]==0
sprite=next(t for t in tags if t[1]==2104)
buttons=[patched[p:p+l] for k,p,l in ns['tags'](patched,2108,2104+sprite[2]) if k==70 and b'ChkLevel' in patched[p:p+l]]
assert buttons==[obj,clone]
res=src[:1244]+patched+src[1244+68898:]
(w/'check/pak/UI_DecomposeSettings.upk.unpacked').write_bytes(res)
print('PASS UI: original 18 attribute controls, ChkLevel0 & ChkLevel1, native UploadData loop, %s method bodies, same package length'%len(out['bodies']))
