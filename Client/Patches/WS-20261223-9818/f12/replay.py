# Bounded replay of patched AVM2 methods against mock objects at the GFx interface.
from pathlib import Path
import struct,itertools
w=Path(__file__).resolve().parent
exec((w/'abc_dump.py').read_text().split('for p in (root/')[0])
exec((w/'abc_disasm.py').read_text().split('for file,ids in')[0])
buff=(w/'check/pak/UI_DecomposeSettings.upk.unpacked').read_bytes()[1244:1244+68898]
start=8+(5+4*(buff[8]>>3)+7)//8+4
t=list(tags(buff,start,len(buff)))
_,offset,n=next(t1 for t1 in t if t1[0]==82)
abc=parse_abc(buff[buff.index(0,offset+4)+1:offset+n])
_,base,n=next(t1 for t1 in t if t1[0]==39 and b'ChkLevel0' in buff[t1[1]:t1[1]+t1[2]])
namesOnStage=[buff[p+26:p+l-1].decode() for k,p,l in tags(buff,base+4,base+n) if k==70 and b'CheckButton' in buff[p:p+l]]
assert sorted(namesOnStage)==sorted(['ChkLevel0','ChkLevel1']+['ChkAttr'+str(i) for i in range(18)])
def run(idx,obj,param=None):
 b=next(m for m in abc['bodies'] if m['method']==idx)
 cmds={}
 for line in disasm(bytes.fromhex(b['code']),abc):
  pos,hexdata,mn,args,*_=line.split(' ')
  p=int(pos,16);cmds[p]=(mn,list(map(int,args.split(','))) if args else [],p+len(hexdata)//2)
 loc=[obj,param]+[None]*(b['locals']-2)
 stack=[];ip=0;history=[]
 for _ in range(4000):
  assert len(stack)<=b['stack'],(idx,ip,len(stack),b['stack'])
  op,args,nxt=cmds[ip]; a=args[0] if args else 0
  if op in ('nop','coerce','label','convert_i'):pass
  elif op=='pushscope':stack.pop()
  elif op=='pushnull':stack.append(None)
  elif op.startswith('getlocal'):stack.append(loc[a if args else int(op[-1])])
  elif op.startswith('setlocal'):loc[a if args else int(op[-1])]=stack.pop()
  elif op in ('pushbyte','pushshort'):stack.append(a)
  elif op=='pushstring':stack.append(abc['strings'][a])
  elif op=='dup':stack.append(stack[-1])
  elif op in ('findpropstrict','getlex'):stack.append(a)
  elif op=='newarray':assert not a;stack.append([])
  elif op=='0x87':stack.pop()
  elif op=='0xc2':loc[a]+=1
  elif op=='add':r=stack.pop();stack.append(str(stack.pop())+str(r))
  elif op=='getproperty':
   key=stack.pop() if a==1010 else abc['names'][a]
   v=stack.pop()
   stack.append(len(v) if key=='length' else 'click' if a==791 else v[key])
  elif op=='setproperty':
   val=stack.pop();key=stack.pop() if a==1010 else abc['names'][a];v=stack.pop();v[key]=val
  elif op=='constructprop':
   assert stack.pop()==30 and a==30;stack.append({})
  elif op in ('callpropvoid','callsupervoid'):
   pars=[stack.pop() for z in range(args[1])][::-1];v=stack.pop()
   if a==822:v.append(pars[0])
   elif a==940:history.append(pars)
   else:assert a in {69,293,356,363},a
  elif op=='jump':nxt=a
  elif op=='iffalse':
   if not stack.pop():nxt=a
  elif op in ('ifne','iflt'):
   r,l=stack.pop(),stack.pop()
   if (l!=r if op=='ifne' else l<r):nxt=a
  elif op=='returnvoid':
   assert not stack
   return history
  else:raise ValueError((idx,op,args))
  if nxt<ip:assert cmds[nxt][0]=='label'
  ip=nxt
 raise ValueError('loop')
for count,woma,zuma in itertools.product([1,2],[False,True],[False,True]):
 panel={name:{'selected':False} for name in namesOnStage}
 panel.update(AttrChkBoxes=[],AttrChkBoxIds=[],LvChkBoxes=[],LvChkBoxIds=[],ClickConfirmSettingsHandler='fn',ConfirmSettingBtn={},LevelSettingsTitleTf={},AttrSettingsTitleTf={})
 run(518,panel)
 assert panel['LvChkBoxIds']==[0,1]
 run(524,panel,dict(PanelTitle='test',LevelSettingTitle='test',AttrSettingTitle='test',ConfirmBtn='test'))
 assert '武器' in panel['LevelSettingsTitleTf']['htmlText']
 run(522,panel,[dict(Desc=str(i),Id=i,IsCheck=i%2==0) for i in range(18)])
 run(523,panel,[dict(Desc='一键分解沃玛档装备',Id=0,IsCheck=woma),dict(Desc='test',Id=1,IsCheck=zuma)][:count])
 assert '祖玛' in panel['ChkLevel1']['label'] and '沃玛' in panel['ChkLevel0']['label']
 if count==1:panel['ChkLevel1']['selected']=zuma
 (call,attrs,levels),=run(525,panel)
 assert call=='ASUploadSettings'
 assert attrs==[dict(Id=i,Selected=i%2==0) for i in range(18)]
 assert levels==[dict(Id=0,Selected=woma),dict(Id=1,Selected=zuma)]
print('PASS 8 GFx-boundary replays of patched AVM2: 18 attributes preserved, 2 levels, all flags; no assertion on native C++ serialization')
