from pathlib import Path
import sys,json
from theme import patch,EXISTING,EXTRA

root=Path(sys.argv[1])
def read(d):
    path=root/d
    obj=json.loads((path/'questtrace-abc.json').read_text())
    body={i['method']:i for i in obj['bodies']}
    return obj,body,(path/'pak/UI_MsgBall.upk.unpacked').read_bytes()
before,base,src=read('msg')
after,changed,dst=read('check')
assert patch(src)==dst and before['classes']==after['classes'] and before['names']==after['names']
assert before['strings']+list(EXTRA)==after['strings']
assert set(base)==set(changed)
assert [k for k in changed if changed[k]['code']!=base[k]['code']]==[937]
fn=changed[937]
assert fn['meta']['label'].endswith('MsgButtonBar.addNewButton')
code=bytes.fromhex(fn['code'])
assert code[48:]==bytes.fromhex(base[937]['code'])[80:]
assert fn['stack']==base[937]['stack'] and fn['locals']==base[937]['locals']
# Execute the actual compiled prefix through its return or native continuation.
def filtered(msg):
    reg=[object(),msg,None]
    st=[]
    pc=0
    for _ in range(48):
        if pc==48:
            assert not st and reg[2]==0
            return False
        op=code[pc]
        pc+=1
        if op==0xd0 or op==0xd1 or op==0xd2: st.append(reg[op-0xd0])
        elif op==0x30:st.pop()
        elif op==0xd6:reg[2]=st.pop()
        elif op==0x24:st.append(code[pc]);pc+=1
        elif op in (0x66,0x2c):
            idx=(code[pc]&127)+(code[pc+1]<<7)
            pc+=2
            if op==0x66:
                assert after['names'][idx]=='tips'
                st.append(st.pop().get('tips'))
            else:st.append(after['strings'][idx])
        elif op in (0x12,0x19,0x1a):
            off=int.from_bytes(code[pc:pc+3],'little',signed=True)
            pc+=3
            take=st.pop() is None if op==0x12 else ((st.pop()==st.pop())==(op==0x19))
            if take:pc+=off
        elif op==0x47:
            assert not st
            return True
        else:raise ValueError(hex(op))
    raise ValueError('no return')
for i in range(100):
    for title in EXISTING+EXTRA:assert filtered(dict(tips=title,num=i,type=1))
    for title in ['邮件','组队邀请','公会','签到','领取奖励','礼包','周末礼包','',None]:
        assert not filtered(dict(tips=title,num=i,type=1))
assert not filtered(None) and not filtered({'num':2})
print('PASS 1245 method bodies checked, one addNewButton filter changed. 100 repeat rounds plus missing or null data.')
