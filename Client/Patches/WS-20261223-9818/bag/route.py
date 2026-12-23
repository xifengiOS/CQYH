from build import *
def patch(p,q,v):changes.append((p,q,v))
def extend(p,q,n,extra,count=1):
 assert a[p:p+len(u(n))]==u(n)
 patch(p,p+len(u(n)),u(n+count))
 patch(q,q,extra)
def get(n):return b'\x66'+u(n)
def put(n):return b'\x61'+u(n)
def lex(n):return b'\x60'+u(n)
def invoke(n,num):return b'\x4f'+u(n)+u(num)
def instantiate(n):return b'\x5d'+u(n)+b'\x4a'+u(n)+b'\x00'
def cond(op,skip):return bytes([op])+skip.to_bytes(3,'little',signed=True)
def push(n):return b'\x24'+bytes([n])
def enter(i,prefix):edit(i,raw(i)[:2]+prefix+raw(i)[2:])
# Public properties and frame listener dedicated to this movie.
labels=['mouseX','mouseY','cqCursor','cqTick','cqUntil','cqAlternate','cqCover','cqPick']
names=list(range(1731,1739))
X,Y,CURSOR,TICK,DEADLINE,ALT,COVER,PICK=names

strings=[k.encode('utf8') for k in labels]
extend(137,26271,1804,b''.join(u(len(k))+k for k in strings),len(strings))
extend(28131,35045,1731,b''.join(hx('0701')+u(1804+i) for i in range(len(labels))),len(labels))
extend(35045,41351,1294,hx('01070f0000 01071d0000'),2)
def slot(n,t):return u(n)+hx('0000')+u(t)+hx('00')
def method(n,m):return u(n)+hx('0100')+u(m)
extend(49594,50130,86,slot(CURSOR,10)+method(TICK,1294)+slot(COVER,10)+method(PICK,1295),4)
patch(52989,52990,hx('02')+slot(DEADLINE,2)+slot(ALT,6))
bag=lex(966);deadline=bag+get(DEADLINE);clear=bag+push(0)+put(DEADLINE)
now=hx('5de60c46e60c00')
self=hx('d0');icon=self+get(CURSOR);cover=self+get(COVER);group=self+get(798)
listener=lex(15)+get(1437)+self+get(TICK)
pickEvent=lex(29)+get(1331)+self+get(PICK)
erase=clear+self+listener+invoke(112,2)+self+icon+invoke(1398,1)+self+hx('20')+put(CURSOR)
erase+=cover+pickEvent+invoke(112,2)+group+cover+invoke(1398,1)+self+hx('20')+put(COVER)+hx('47')
move=b''.join(icon+self+get(src)+push(16 if src==X else 15)+hx('a1')+put(dst) for src,dst in [(X,1396),(Y,1397)])+hx('47')
tick=hx('d030')+deadline+now+cond(0x17,len(erase))+erase+move
# All 64 slot anchors independently verified as (43 * col,43 * row) by grid.py.
def cell(axis):return cover+get(axis)+push(43)+hx('a373')
index=cell(Y)+push(8)+hx('a2')+cell(X)+hx('a0')
lookup=group+hx('2ca30c')+index+hx('a02ca40ca046da0b01d6')
toggle=bag+hx('2a')+get(ALT)+hx('96')+put(ALT)
prefix=ext+b'\x25'+u(0x51d9)+bag+get(ALT)+hx('73a02410a5')
probe=toggle+prefix+b'\x25'+u(32767)+hx('2401a52401a9a9')+call
send=prefix+hx('d2665b2408a5a9 d2665ca9')+call
def guard(test,op,then):return test+cond(op,len(then)-1)+then
act=guard(hx('d2665c73 25')+u(255)+hx('a8 d2665c'),0x14,send)
act=hx('d2665b2401')+cond(0x13,9)+guard(hx('d2665b2407'),0x14,act)
act=guard(hx('d2')+get(134)+push(0),0x16,act)
act=guard(hx('d2'),0x12,act)
# MouseEventEx.buttonIdx is uint. Accept left (0) and right (1) only.
act=guard(raw(921)[2:10]+push(1),0x17,lookup+act)
pick=hx('d030d1')+invoke(1444,0)+guard(deadline,0x12,clear+act)
def body(i,b):return u(i)+hx('08030c0d')+u(len(b))+b+hx('0000')
extend(53917,len(a),1243,body(1294,tick)+body(1295,pick),2)
initialize=self+instantiate(10)+put(COVER)
g=cover+get(1403)
initialize+=g+push(0)+push(1)+push(100)+hx('a3')+invoke(1405,2)
initialize+=g+push(0)*2+(b'\x25'+u(344))*2+invoke(1408,4)+g+invoke(1409,0)
initialize+=cover+pickEvent+invoke(111,2)+group+cover+invoke(1391,1)
initialize+=self+instantiate(10)+put(CURSOR)+icon+hx('27')+put(1392)+icon+hx('27')+put(1388)
# Red refuse bin, independent of CLIK button instances and event listeners.
graphics=icon+get(1403)
initialize+=graphics+push(1)+push(0)+invoke(1404,2)
initialize+=graphics+push(121)+push(17)+hx('a5')+invoke(1405,1)
for rect in [(11,1,10,4),(3,5,26,4),(6,10,20,19)]:
 initialize+=graphics+b''.join(map(push,rect))+invoke(1408,4)
initialize+=graphics+invoke(1409,0)
initialize+=graphics+push(1)+hx('90')+invoke(1405,1)
for x in (10,15,20):initialize+=graphics+push(x)+push(13)+push(2)+push(12)+invoke(1408,4)
initialize+=graphics+invoke(1409,0)
initialize+=self+icon+invoke(1391,1)+self+listener+invoke(111,2)
arm=bag+now+b'\x25'+u(15000)+hx('a0')+put(DEADLINE)+self+hx('20')+invoke(TICK,1)+probe
edit(1083,hx('d030')+deadline+cond(0x12,len(clear)+1)+clear+hx('47')+icon+cond(0x11,len(initialize))+initialize+arm,locals=3)
edit(1084,hx('d030 d066d907 2cb80d 61d206')+raw(1084)[0x18:])
for i in (637,752,1226,1076,1077,1078):enter(i,clear)
output()
