from pathlib import Path
p=Path('base/AssistDrop.txt')
orig=p.read_bytes()
text=orig.decode('utf-16le')
loot=Path('base/ws_auto_loot.txt').read_bytes().decode('ascii')
def newline(s):
 assert s.endswith('\n')
 return '\r\n' if s.endswith('\r\n') else '\n'
rows=[r.split('\t') for r in text.splitlines()]
template=next(r for r in rows if r[0]=='1041')
assert template[3:12]==['1','','1','1','0','1','0','1','0']
for group,item,name in [('1276','39003','驯兽币'),('1277','91127','屠魔令')]:
 assert not any(r[0]==group or r[1]==item for r in rows if len(r)>1)
 assert not any(r.split()[0]==group or r.split()[1]==item for r in loot.splitlines() if r and r[0].isdigit())
 assert any(r.startswith(item+'\t'+name+'\t') for r in Path('base/item.txt').read_bytes().decode('utf-16le').splitlines())
 text+='\t'.join([group,item,name]+template[3:12]+[str(1000000+int(item)),name])+newline(text)
 loot+=f'{group} {item} 1 1'+newline(loot)
assert text.encode('utf-16le').startswith(orig)
Path('edit/AssistDrop.txt').write_bytes(text.encode('utf-16le'))
Path('ws_auto_loot.txt').write_bytes(loot.encode('ascii'))
