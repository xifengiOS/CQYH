#include "ws_realm_switches.h"
#include <cassert>
#include <string>
using namespace cqyh::realm;
int main() {
    Switches cfg;
    assert(cfg.node==7 && cfg.talents && cfg.charms && cfg.refine);
    const int expected[]={1,1,2,3,4,5,5,5};
    for (unsigned n=0;n<8;++n) {
        assert(GuildTier(n)==expected[n]);
        for(int mask=0;mask<8;++mask) {
            std::string row="WS_SWITCH_V1 "+std::to_string(n)+" "+
                std::to_string(mask&1)+" "+std::to_string((mask>>1)&1)+" "+
                std::to_string(mask>>2);
            assert(Parse(row.c_str(), cfg));
            assert(cfg.node==n && cfg.talents==bool(mask&1) &&
                cfg.charms==bool(mask&2) && cfg.refine==bool(mask&4));
        }
    }
    cfg={3,false,false,false};
    for(auto row:{"", "WS_SWITCH_V1 8 1 1 1","WS_SWITCH_V1 7 1 1",
                  "WS_SWITCH_V1 7 1 1 1\nextra","WS_SWITCH_V1 7 1 x 1"}) {
        assert(!Parse(row,cfg));
        assert(cfg.node==3 && !cfg.charms && !cfg.talents && !cfg.refine);
    }
    OnlineMinute m;
    assert(!m.Ready(false, 1) && !m.Ready(true, 1000) && !m.Ready(true,60999));
    assert(m.Ready(true,61000)); m.Paid(61000);
    assert(!m.Ready(true,61001) && !m.Ready(false,120000));
    assert(!m.Ready(true,121001) && !m.Ready(true,181000));
    assert(m.Ready(true,181001) && m.Ready(true,601001));
    m.Paid(601001);
    assert(!m.Ready(true,601002) && m.Ready(true,661001));
}
