from pathlib import Path
import json,struct
r=json.loads(Path("questtrace-abc.json").read_text(encoding="utf8"))
src=Path('pak/UI_BagWidget.upk.unpacked').read_bytes()
off=6516+r['abc_offset'];a=src[off:off+r['abc_bytes']]
def u(n):return bytes([n]) if n<128 else bytes([(n&127)|128])+u(n>>7)
def hx(s):return bytes.fromhex(s)
def old(i):return next(t for t in r['bodies'] if t['method']==i)
def raw(i):return bytes.fromhex(old(i)['code'])
def edit(i,b,stack=7,locals=None):
 t=old(i)
 def header(x,l,s):return b''.join(map(u,[i,x,l,t['scope'],t['maxscope'],s]))
 h=header(t['stack'],t['locals'],t['size'])
 p=t['offset'];assert a[p-len(h):p]==h
 changes.append((p-len(h),p+t['size'],header(stack,locals or t['locals'],len(b))+b))
changes=[]
def output():
 global a
 for p,q,b in sorted(changes,reverse=True):a=a[:p]+b+a[q:]
 def replace(i,b):
  global a
  old=r["strings"][i].encode();needle=u(len(old))+old
  assert a.count(needle)==1
  a=a.replace(needle,u(len(b))+b)
 replace(1719,b'ASSelectTrackForceID')
 replace(1720,'点击销毁后请在15秒内选择一格，再次点击可取消。确认后整组销毁，绑定物品不返金币。'.encode())
 for i in [i for i,t in enumerate(r["strings"]) if t.startswith("__setProp_")]+[1446,1426,1427,1439,1662,1644,1648,1622,1477]:
  n=len(a)-r['abc_bytes']
  if n<=0:break
  old=r['strings'][i].encode()
  k=max(6,len(old)-n+int(len(old)>=128))
  if k>=128:k-=1
  replace(i,(("p"+str(i)).encode()+b"_"*k)[:k] if old.startswith(b"__setProp") else old[:k])
 assert len(a)==r['abc_bytes'],len(a)-r['abc_bytes']
 ns={'__file__':'abc_dump.py'}
 exec(Path('abc_dump.py').read_text().split('for p in (root/')[0],ns)
 out=ns['parse_abc'](a);assert all(x==y or '__setProp_' in x for x,y in zip(r['names'],out['names']));assert len(out['bodies'])==1245;Path('new.json').write_text(json.dumps(out),encoding='utf8')
 print([(t["method"],t["size"]) for t in out["bodies"] if t['method']>=1294 or t['code']!=old_body(t['method'])])
 Path('check/pak/UI_BagWidget.upk.unpacked').write_bytes(src[:off]+a+src[off+len(a):])
def old_body(i):return raw(i).hex()
ext=hx('60f10b2cb70d')
call=hx('4ff20b0247')
if __name__=='__main__':
 edit(1083,hx('d030')+ext+b'\x25'+u(0x51da)+hx('2410a5 2401 a1')+call)
 output()
