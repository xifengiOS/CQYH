#include <cassert>
#include <cstring>
#include "ws_loot_filter.h"
#include "ws_bicheng_policy.h"
#include "ws_boss_rewards.h"

int main() {
    cqyh::pickup::LootFilter f;
    bool valuable=false;
    auto check=[&](bool enabled) {
        for(unsigned g=1272;g<=1274;g++) {
            valuable=false;
            assert(f.allows(g,valuable)==enabled && valuable==enabled);
        }
    };
    unsigned char bits[384]={};
    char buf[392]={};
    check(true);
    assert(f.apply(1120,bits,280));
    assert(f.save(buf,sizeof(buf))==288 && f.restore(buf,288));
    check(true);
    std::memcpy(buf,"WSLF1NEW",8);
    buf[8]=4;
    assert(f.restore(buf,sizeof(buf)));
    check(true);
    valuable=false;
    assert(f.allows(2,valuable)&&!valuable&&!f.allows(3,valuable));
    assert(f.save(buf,sizeof(buf))==392&&!memcmp(buf,"WSLF2NEW",8));
    assert(f.restore(buf,392));
    check(true);
    assert(f.apply(1536,bits,sizeof(bits)));
    assert(f.save(buf,sizeof(buf))==392&&f.restore(buf,392));
    check(false);
    assert(!f.restore(buf,391));
    int count=0;
    for (int i=52;i<256;++i) {
        auto r=cqyh::bicheng::Exchange(i);
        if(!r.reward)continue;
        int tier=i/10<13?0:i/10<18?1:2;
        assert(r.material==111005 && r.count==100*(tier+1));
        assert(r.previous==(tier ? cqyh::bicheng::Exchange(i-(tier==2?50:70)).reward:0));
        ++count;
    }
    assert(count==105);
    using namespace cqyh::boss_rewards;
    static_assert(sizeof(Guaranteed)/sizeof(*Guaranteed)==3);
    static_assert(Guaranteed[2].item==1510117&&Guaranteed[2].maximum==5);
    static_assert(Guaranteed[0].item==111005&&Guaranteed[0].maximum==10);
    static_assert(Guaranteed[1].item==1510116&&Guaranteed[1].maximum==3&&Charm==90226);
}
