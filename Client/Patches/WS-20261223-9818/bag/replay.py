from build import *
package=Path('check/pak/UI_BagWidget.upk.unpacked').read_bytes()
ns={'__file__':'abc_dump.py'}
exec(Path('abc_dump.py').read_text().split('for p in (root/')[0],ns)
q=ns['parse_abc'](package[off:off+len(a)])
classState={1735:0,1736:False}
panel={1731:160,1732:270,1733:None,1734:"tick",1737:None,1738:"pick",798:{}}
bodies={t["method"]:t for t in q["bodies"]}
def run(method,time,container=1,slot=1,button=0,item=100):
 body=bodies[method]
 b=ns['Reader'](bytes.fromhex(body['code']))
 stack=[];push=stack.append;pop=stack.pop
 while b.p<len(b.b):
  assert len(stack)<=body['stack']
  if method not in (1083,1294,1295) and b.b[b.p:]==raw(method)[2:]:
   assert not stack
   return 'original'
  op=b.u8()
  if op==0xd0:push(panel if method in (1083,1294,1295) else {91:container,92:slot,134:item})
  elif op==0xd1:push({187:button})
  elif op==0xd2:push(loc2)
  elif op==0xd6:loc2=pop()
  elif op==0x20:push(None)
  elif op==0x27:push(False)
  elif op==0x87:assert pop()==278
  elif op==0x90:push(-pop())
  elif op==0x4a:
   x=b.u30();assert b.u30()==0 and pop()==x
   push({1403:"graphics"} if x==10 else {})
  elif op==0x30:pop()
  elif op==0x60:push({966:classState,1521:'ext',278:278,15:{1437:'frame'},29:{1331:'click'}}[b.u30()])
  elif op==0x66:
   n=b.u30();push(pop()[n])
  elif op==0x61:
   v=pop();pop()[b.u30()]=v
  elif op==0x5d:push(b.u30())
  elif op==0x46:
   n=b.u30();count=b.u30()
   if n==1498:
    assert count==1
    name=pop();obj=pop()
    push(obj.get(name));continue
   assert pop()==n==1638 and count==0
   push(time)
  elif op in (0x11,0x12):
   offset=int.from_bytes(b.raw(3),'little',signed=True)
   if bool(pop())==(op==0x11):b.p+=offset
  elif op in (0x10,0x13,0x14,0x15,0x16,0x17):
   offset=int.from_bytes(b.raw(3),'little',signed=True)
   if op==0x10:b.p+=offset
   else:
    y,x=pop(),pop()
    if {0x13:x==y,0x14:x!=y,0x16:x<=y,0x15:x<y,0x17:x>y}[op]:b.p+=offset
  elif op==0x47:
   assert not stack
   return None
  elif op==0x4f:
   target=b.u30();count=b.u30()
   if target!=1522:
    args=[pop() for _ in range(count)]
    obj=pop()
    if target==1734:run(1294,time)
    if target==1391:obj.setdefault('children',[]).append(args[0])
    if target==1398:obj['children'].remove(args[0])
    continue
   assert count==2
   arg=pop()
   assert pop()=='ASSelectTrackForceID' and pop()=='ext' and not stack and b.u8()==0x47
   return arg
  elif op==0x2a:push(stack[-1])
  elif op==0x25:push(b.u30())
  elif op==0x24:push(b.u8())
  elif op==0x2c:push(q['strings'][b.u30()])
  elif op==0x96:push(not pop())
  elif op==0x73:push(int(pop()))
  elif op in (0xa0,0xa1,0xa2,0xa3,0xa5,0xa8,0xa9):
   y,x=pop(),pop()
   push({0xa0:lambda:str(x)+str(y) if isinstance(x,str) else x+y,0xa1:lambda:x-y,0xa2:lambda:x*y,0xa3:lambda:x/y,0xa5:lambda:x<<y,0xa8:lambda:x&y,0xa9:lambda:x|y}[op]())
  else:raise ValueError((b.p,hex(op)))
 raise ValueError()
for i in [921,922,923,924,964,965,966,967]:
 assert bodies[i]['code']==old_body(i)
assert run(1083,100)==0x51daffff
assert panel[1733][1396]==144 and panel[1733][1397]==255
assert len(panel[798]['children'])==1
run(1083,150);run(1294,151);assert not panel[798]['children']
assert run(1083,200)==0x51d9ffff
run(1294,15200);assert panel[1733]==None and not panel[798]['children']
for i in range(64):
 for c,slot,item,button in [(1,i,11,0),(7,255-i,59,0),(1,i,11,1),(7,255-i,59,1),(1,i,11,2),(1,i,0,1),(1,i,-1,1),(2,i,3,1),(1,256,4,1),(1,i,-1,0),(1,i,0,0),(2,i,3,0),(1,256,4,0)]:
  tag=run(1083,200)
  assert tag in (0x51d9ffff,0x51daffff)
  panel[798]['slot%d_mc'%i]={91:c,92:slot,134:item}
  panel[1737].update({1731:i%8*43+21,1732:i//8*43+21})
  response=run(1295,202,button=button)
  if button in (0,1) and item>0 and c in (1,7) and slot<=255:
   assert response==(tag&0xffff0000)|c<<8|slot,(i,response)
  else:assert response==None
  assert run(1295,203,button=1)==None;assert run(1295,203)==None
  run(1294,204)
  assert not panel[798]['children'] and not panel['children']
print('PASS 64 mapped slots x 13 cases, actual per-item container/slot, invalid probe, cursor offset, timeout, right-click, empty and non-bag slots, repeated click, original shared classes unmodified')
