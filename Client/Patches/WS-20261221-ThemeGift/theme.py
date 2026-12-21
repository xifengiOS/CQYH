"""Patch only the message bar for the verified seven-class UI build."""
import hashlib
from pathlib import Path
import sys

BASE = "642de88c7332cb2d7d2e463d14550b44bbf900c490ab2feefd5bdf9d3ce1b2de"
ABC = 32737 + 14786
CODE = ABC + 97462  # MsgButtonBar.addNewButton
EXISTING = ("叨鱼验证设置", "关注企微领好礼")
EXTRA = ("主题礼包", "每周主题礼包")


def require(ok):
    if not ok:
        raise ValueError("Unexpected UI_MsgBall layout")


def u30(num):
    return bytes([num]) if num < 128 else bytes([128 | (num & 127)]) + u30(num >> 7)


def read(buf, pos):
    value = 0
    for shift in range(0, 35, 7):
        b = buf[pos]
        pos += 1
        value |= (b & 127) << shift
        if b < 128:
            return value, pos
    raise ValueError("Invalid count")


def strings(buf):
    pos = ABC + 4
    for _ in range(2):
        count, pos = read(buf, pos)
        for _ in range(1, count):
            _, pos = read(buf, pos)
    count, pos = read(buf, pos)
    start = pos + 8 * max(0, count - 1)
    count, pos = read(buf, start)
    values = ['']
    for _ in range(1, count):
        n, pos = read(buf, pos)
        values.append(buf[pos:pos+n].decode('utf8'))
        pos += n
    return start, pos, values


def patch(src):
    require(hashlib.sha256(src).hexdigest() == BASE)
    first, last, table = strings(src)
    require(len(table) == 1565 and tuple(table[-2:]) == EXISTING)
    require(src[CODE-2:CODE] == u30(792))
    require(src[CODE+80:CODE+85] == bytes.fromhex('d112c20200'))
    extra = b''.join(u30(len(t.encode())) + t.encode() for t in EXTRA)
    # Cache dat.tips once in temporary 2. All temporaries in the original
    # initialization block are assigned again before first read in the body.
    # Null data follows the native null check. Other buttons continue at +80.
    prologue = bytearray.fromhex('d030d112260000d166ee0bd6')
    for i in range(1563, 1567):
        prologue += b'\xd2\x2c' + u30(i)
        if i == 1566:
            prologue += bytes.fromhex('1a010000')
        else:
            prologue += b'\x19' + (44-len(prologue)-4).to_bytes(3,'little')
    prologue += bytes.fromhex('472400d6')
    require(len(extra) + len(prologue) == 80)
    res = (src[:first] + u30(len(table)+2) + src[first+2:last] + extra
           + src[last:CODE-2] + u30(792-len(extra)) + prologue + src[CODE+80:])
    require(len(res) == len(src) and strings(res)[2] == table + list(EXTRA))
    require(res[CODE+80:] == src[CODE+80:])
    return res


if __name__ == '__main__':
    Path(sys.argv[2]).write_bytes(patch(Path(sys.argv[1]).read_bytes()))
