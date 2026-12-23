from build import *
import re
rawsw=src[6516:off]
for m in re.finditer(rb'slot\d+_mc',rawsw):
 i=int(m.group()[4:-3])
 p=rawsw.rfind(b'CommonContainerSlot\0',0,m.start())+20
 b=rawsw[p:m.start()]
 if b.startswith(bytes.fromhex('c900004007')):b=b[5:]; bits=f'{int.from_bytes(b,"big"):0{len(b)*8}b}'; n=int(bits[:8],2);bits=bits[8:]
 else:bits=f'{int.from_bytes(b,"big"):0{len(b)*8}b}'; n=int(bits[2:7],2); bits=bits[7:]
 x=int(bits[:n] or "0",2);y=int(bits[n:n*2] or "0",2)
 assert x==860*(i%8) and y==860*(i//8),(i,x,y)
