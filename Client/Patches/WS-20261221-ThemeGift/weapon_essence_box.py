"""Append a separate seven-class weapon essence box and automatic loot group.
Run with the original release tables as inputs. Never modify an input in place.
"""
from pathlib import Path
import sys
def patched(buf,kind):
    encoding='utf-16' if buf.startswith(b'\xff\xfe') else 'utf-8-sig' if buf.startswith(b'\xef\xbb\xbf') else 'utf-8'
    text=buf.decode(encoding)
    assert text.endswith('\n') and '1510117' not in text and '武器精粹盒' not in text
    nl='\r\n' if text.endswith('\r\n') else '\n'
    if kind=='server-loot':
        assert '1274 1510116 1 1' in text and not any(s.startswith('1275 ') for s in text.splitlines())
        line='1275 1510117 1 1'
    else:
        rows=[s.split('\t') for s in text.splitlines()]
        header=rows[0]
        def fetch(key):
            found=[r for r in rows if r[0]==key]
            assert len(found)==1 and len(found[0])==len(header)
            return dict(zip(header,found[0]))
        if kind=='client-loot':
            assert not any(r[0]=='1275' for r in rows)
            row=fetch('1274')
            row.update(ID='1275',Items='1510117',Name='武器精粹盒',KeyString='武器精粹盒',Sort='2510117')
            assert row['AutoPick']=='1' and row['AutoDecompose']=='0'
        else:
            row=fetch('1510116')
            gift=fetch('1510202')
            assert row['DurType']=='DURTYPE_STACK' and row['BindType']=='3' and not row['Script']
            row.update(ID='1510117',Name='武器精粹盒',Dur='100',Description='右键打开，每次随机获得1至10个本职业武器精粹。',DisplayIcon=gift['DisplayIcon'],DropMesh=gift['DropMesh'])
            for key in ['111058','111059','111078','111091','111060','111301','111401']:
                material=fetch(key)
                assert material['Name'].endswith('武器精粹') and int(material['Dur'])>=10
        line='\t'.join(row[k] for k in header)
    result=(text+line+nl).encode(encoding)
    assert result.startswith(buf)
    return result
if __name__=='__main__':
    src,dst=map(Path,sys.argv[1:])
    assert src.resolve()!=dst.resolve()
    dst.mkdir(exist_ok=True,parents=True)
    for name,kind in [('item.txt','item'),('AssistDrop.txt','client-loot'),('ws_auto_loot.txt','server-loot')]:
        if (src/name).is_file():
            (dst/name).write_bytes(patched((src/name).read_bytes(),kind))
            print('PASS',src.name,name)
