from pathlib import Path
import re
base=Path('cfg/base')
assert len(list(base.glob('item*.txt')))==len(list(base.glob('StringMap*.txt')))==5
for f in base.glob('*.txt'):
 lines=f.read_bytes().decode('utf-16le').splitlines(keepends=True)
 n=0
 if f.stem.lower().startswith('item'):
  col=lines[0].split('\t').index('CanDelete')
  for i,line in enumerate(lines):
   cells=line.split('\t')
   if not cells[0].isdecimal() or int(cells[0])<1: continue
   if cells[col] in ('0',''):
    cells[col]='1';n+=1;lines[i]='\t'.join(cells)
   else:assert cells[col]=='1', (f.name,i,cells[col])
  assert n>3000
 else:
  for i,line in enumerate(lines):
   t=line.split('\t')
   if t[0]=='MMOGame.Bag.DestoryItemTips':msg='点击此按钮，再点击要销毁的背包物品。未绑定物品按售出价补偿金币，绑定物品不补偿。'
   elif t[0]=='MMOGame.Bag.ConfirmDestroyItem':msg='确定销毁%s吗？整组销毁后无法找回。绑定物品不补偿金币。'
   else:continue
   t[1]=t[2]=msg;n+=1;lines[i]='\t'.join(t)
  assert n==2,(f,n)
 (Path('cfg/edit')/f.name).write_bytes(''.join(lines).encode('utf-16le'))
 print(f.name,n)
