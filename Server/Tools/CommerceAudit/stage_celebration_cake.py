"""Stage celebration cake and lucky charm data and annotate an existing P-shop without replacing its catalogue."""
from pathlib import Path
import argparse

ID = "19990006"
NAME = "庆典蛋糕"


def table(path):
    raw = path.read_bytes()
    codec = 'utf-16' if raw.startswith(b'\xff\xfe') else 'utf-8-sig' if raw.startswith(b'\xef\xbb\xbf') else 'utf-8'
    text = raw.decode(codec)
    return text, codec, '\r\n' if '\r\n' in text else '\n'


def item(source, dest):
    text, codec, nl = table(source)
    rows = [line.split('\t') for line in text.splitlines()]
    keys = rows[0]
    def template(key):
        matches = [r for r in rows if r[0] == key]
        if len(matches) != 1 or len(matches[0]) != len(keys):
            raise ValueError(f'Invalid template {key} in {source}')
        return dict(zip(keys, matches[0]))
    product = template('19990001')
    look = template('1501101')
    for field in ('DisplayIcon','DropMesh','SoundActionType'):
        product[field] = look[field]
    product.update(ID=ID,Name=NAME,RequireLevel='1',MaxOwn='99999',Dur='100',
                   Price='0',CanSell='0',Script='',Description='右键使用，获得100万金币。')
    line = '\t'.join(product[k] for k in keys)
    if any(r[0] == ID for r in rows):
        if template(ID) != product:
            raise ValueError('Another item uses the cake ID')
    else:
        text += ('' if text.endswith('\n') else nl) + line + nl
    dest.write_bytes(text.encode(codec))


def catalogue(source, dest, item_path, armor_path):
    names = {}
    for f in (item_path, armor_path):
        for line in table(f)[0].splitlines():
            cols = line.split('\t')
            if cols[0].isdigit() and len(cols) >= 2:
                names[cols[0]] = cols[1]
    text, codec, nl = table(source)
    rows = [row.split('\t') for row in text.splitlines()]
    if rows[0][-1] == 'ItemName':
        rows = [row[:-1] for row in rows]
    expected = 'ItemID ItemCount Page Flag CurrentPrice OriginalPrice RenQi ShowPos ShowPic HotIndex FitClass'.split()
    if rows[0] != expected or any(len(r)!=len(expected) for r in rows):
        raise ValueError('Unexpected shop schema')
    for product,price in [(ID,'25'),('91117','1')]:
        entry = [product,'1','1','1',price,price,'1','0','0','','127']
        existing = [r for r in rows[2:] if r[0] == product]
        if not existing:
            rows.append(entry)
        elif existing != [entry]:
            raise ValueError('Unexpected shop listing for '+product)
    rows[0].append('ItemName')
    rows[1].append('Client')
    for r in rows[2:]:
        if not names.get(r[0]):
            raise ValueError('Missing item name '+r[0])
        r.append(names[r[0]])
    dest.write_bytes((nl.join('\t'.join(r) for r in rows)+nl).encode(codec))
    print(f'{dest}: {len(rows)-2} products, all named')


def stage(root, out, client=False):
    out.mkdir(exist_ok=True,parents=True)
    item(root/'item.txt',out/'item.txt')
    if not client:
        catalogue(root/'real_money_shop.txt',out/'real_money_shop.txt',out/'item.txt',root/'item_armor.txt')


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('source',type=Path)
    parser.add_argument('output',type=Path)
    parser.add_argument('--client',action='store_true')
    args=parser.parse_args()
    stage(args.source,args.output,args.client)
