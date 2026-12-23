from pathlib import Path
import struct,json
root=Path(__file__).parent
class Reader:
 def __init__(self,b):self.b=b;self.p=0
 def u8(self):v=self.b[self.p];self.p+=1;return v
 def raw(self,n):v=self.b[self.p:self.p+n];self.p+=n;return v
 def u30(self):
  v=0
  for shift in range(0,35,7):
   n=self.u8();v|=(n&127)<<shift
   if n<128:return v
  return v
def tags(b,start,end):
 p=start
 while p+2<=end:
  word=struct.unpack_from('<H',b,p)[0];p+=2;size=word&63;code=word>>6
  if size==63:size=struct.unpack_from('<I',b,p)[0];p+=4
  yield code,p,size;p+=size
  if code==0:break
def parse_abc(b):
 r=Reader(b);r.raw(4)
 ints=[0]+[r.u30() for _ in range(max(0,r.u30()-1))];uints=[0]+[r.u30() for _ in range(max(0,r.u30()-1))];doubles=[0]+[struct.unpack('<d',r.raw(8))[0] for _ in range(max(0,r.u30()-1))]
 strings=['']+[r.raw(r.u30()).decode('utf8') for _ in range(max(0,r.u30()-1))]
 namespaces=[None]+[(r.u8(),strings[r.u30()]) for _ in range(max(0,r.u30()-1))];sets=[None]+[[r.u30() for _ in range(r.u30())] for _ in range(max(0,r.u30()-1))]
 names=['*']
 for _ in range(max(0,r.u30()-1)):
  k=r.u8()
  if k in (7,13):ns=r.u30();name=r.u30();names.append((namespaces[ns][1]+':'+strings[name]).strip(':'))
  elif k in (15,16):names.append(strings[r.u30()])
  elif k in (17,18):names.append('runtime')
  elif k in (9,14):name=r.u30();r.u30();names.append(strings[name])
  elif k in (27,28):r.u30();names.append('multinameL')
  elif k==29:
   base=r.u30();params=[r.u30() for _ in range(r.u30())];names.append(names[base]+'<'+','.join(names[x] for x in params)+'>')
  else:raise ValueError(('multiname',k,r.p))
 methods=[]
 for _ in range(r.u30()):
  count=r.u30();ret=r.u30();params=[r.u30() for _ in range(count)];name=r.u30();flags=r.u8()
  if flags&8:
   for _ in range(r.u30()):r.u30();r.u8()
  if flags&128:
   for _ in range(count):r.u30()
  methods.append(dict(name=strings[name],params=[names[x] for x in params],ret=names[ret],flags=flags))
 for _ in range(r.u30()):
  r.u30();n=r.u30()
  for _ in range(n*2):r.u30()
 def traits(label):
  result=[]
  for _ in range(r.u30()):
   name=r.u30();kind=r.u8();k=kind&15
   if k in (0,6):r.u30();r.u30();v=r.u30();r.u8() if v else None
   elif k in (1,2,3):r.u30();method=r.u30();methods[method]['label']=label+'.'+names[name]
   elif k==4:r.u30();r.u30()
   elif k==5:r.u30();method=r.u30();methods[method]['label']=label+'.'+names[name]
   else:raise ValueError(('trait',k,r.p))
   if kind&64:
    for _ in range(r.u30()):r.u30()
   result.append(names[name])
  return result
 n=r.u30();classes=[]
 for _ in range(n):
  name=r.u30();parent=r.u30();flags=r.u8()
  if flags&8:r.u30()
  for _ in range(r.u30()):r.u30()
  init=r.u30();methods[init]['label']=names[name]+'.constructor';fields=traits(names[name]);classes.append(dict(name=names[name],fields=fields))
 for c in classes:methods[r.u30()]['label']=c['name']+'.classinit';traits(c['name']+'::static')
 for _ in range(r.u30()):init=r.u30();traits('script')
 bodies=[]
 for _ in range(r.u30()):
  method=r.u30();stack=r.u30();locals=r.u30();scope=r.u30();maxscope=r.u30();size=r.u30();offset=r.p;code=r.raw(size)
  for _ in range(r.u30()*5):r.u30()
  traits('body')
  bodies.append(dict(method=method,meta=methods[method],stack=stack,locals=locals,scope=scope,maxscope=maxscope,offset=offset,size=size,code=code.hex()))
 assert r.p==len(b),(r.p,len(b))
 return dict(ints=ints,uints=uints,doubles=doubles,strings=strings,names=names,classes=classes,bodies=bodies)
for p in (root/'swf').glob('*.swf'):
 b=p.read_bytes();n=b[8]>>3;rect=(5+n*4+7)//8;start=8+rect+4
 for code,at,size in tags(b,start,len(b)):
  if code!=82:continue
  abc=at+4;bname=b.index(0,abc);offset=bname+1;data=b[offset:at+size];report=parse_abc(data);report.update(swf=str(p),abc_offset=offset,abc_bytes=len(data))
  out=root/(('minimap' if 'Minimap' in p.name else 'journeyview' if 'JourneyView' in p.name else 'journey' if 'Journey' in p.name else 'questtrace')+'-abc.json');out.write_text(json.dumps(report,indent=2,ensure_ascii=False)+'\n','utf8')
  print(out.name,len(report['classes']),len(report['bodies']))
