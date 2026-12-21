"""Compile the actual pickup handler against a fake drop and notification sink."""
import sys,json
from pathlib import Path
handler,defs,codes,maps,out=map(Path,sys.argv[1:])
codes=json.loads(codes.read_text('utf-8-sig'))
expected={'errItemRecycleGMNotExit':(1793,'回收元宝不足'),'errItemNotEnoughBagSpace':(1752,'背包空间不足')}
variants=list(maps.glob('StringMap*.txt'))
assert len(variants)==5
for variant in variants:
    s=variant.read_text('utf-16')
    for key,(code,label) in expected.items():
        assert codes[key]==code and ('MMOErrorInfo.ERROR_CODE_DEF.'+key+'\t'+label+'\t') in s,variant
s=handler.read_text('utf-8-sig')
s=s[s.index('void CCliMessageHandler::OnPickUpItem('):s.index('void CCliMessageHandler::OnBuyItem(')]
src=r"""
#include <cassert>
#include <cstdio>
#include "error_def.h"
static_assert(errItemBagFull==1793);
struct C2G_PICKUP_ITEM { unsigned dwDropID; unsigned char byPickMode; };
struct CRole {
    int result, calls=0, notices=0, sync=0, error=-1, mode=-1;
    unsigned drop=0;
    void ErrorCodeNotify(int err,unsigned id,int byMode){++notices;error=err;drop=id;mode=byMode;}
};
namespace cqyh {namespace pickup {
    enum class Source {Client,Auto};
    int Submit(CRole* p,unsigned id,Source src){
        assert(src==Source::Client && id==0x50000027); ++p->calls; return p->result;
    }
    bool ShouldResyncPosition(CRole*,unsigned){return true;}
}}
constexpr bool TRUE=true;
struct CCliMessageHandler {
    void DoSyncRolePos(CRole* p,bool flag){assert(flag); ++p->sync;}
    void OnPickUpItem(CRole*,const char*);
};
"""+s+r"""
int main(){
    CCliMessageHandler handler;
    C2G_PICKUP_ITEM req{0x50000027,0};
    int cases[]={errSuccess,errItemBagFull,errDropFaraway,errDropNotFound,errDropProtected,
        errDropFast,errDropOtherStand,errItemBagTooHeavy,errItemRoleDead,errUnknownError};
    for(int code:cases) for(int mode=0;mode<=255;++mode){
        CRole role{code}; req.byPickMode=static_cast<unsigned char>(mode);
        handler.OnPickUpItem(&role,reinterpret_cast<const char*>(&req));
        assert(role.calls==1 && role.notices==(code!=errSuccess));
        assert(role.sync==(code==errDropFaraway));
        if(code!=errSuccess){
            assert(role.drop==req.dwDropID && role.mode==mode);
            assert(role.error==(code==errItemBagFull?1752:code));
        }
    }
    puts("PASS 10 outcomes x 256 mode values, one submit per request, unchanged drop ID, mode and position resync");
}
"""
out.write_text(src,'utf-8')
print('PASS all five StringMaps and WS error table')
