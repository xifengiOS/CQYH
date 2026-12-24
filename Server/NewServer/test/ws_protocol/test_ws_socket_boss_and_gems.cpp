#include <cassert>
#include <cstdio>
#include "ws_gem_recipe.h"
#include "ws_boss_socket_drops.h"
int main() {
 using namespace cqyh;
 for(int id=0;id<10000;++id){
    constexpr int bosses[]={5306,2708,5751,2520,5761,5273,5657,5283,2542,2753,2730};
    bool expected=false;
    for(int boss:bosses)expected|=id==boss;
    for(int a=0;a<3;++a)for(int b=0;b<3;++b){
        int x=0,y=0,calls=0;
        boss_rewards::SocketDrops(id,[&](int cap){assert(cap==3);return calls++==0?a:b;},
            [&](int item){assert(item==91115||item==91116);if(item==91115)++x;else ++y;});
        assert(x==(expected?3+a:0) && y==(expected?3+b:0));
        assert(calls==(expected?2:0));
        assert(x+y<=boss_rewards::MaxSocketDrops);
    }
 }
 for(int n=-1;n<=31;++n){
    int wins=0;
    for(int roll=0;roll<10000;++roll)wins+=gems::Win(n,roll);
    assert(wins==(n>=0 && n<=30?1000+n*300:0));
 }
 assert(gems::Count==16 && gems::Required==10 && gems::Price==5000000 && gems::LuckItem==91117);
 for(const auto& recipe:gems::Recipes)assert(recipe.input+1==recipe.output);
 puts("PASS 90000 boss distributions, 330000 gem outcomes, 16 recipes");
}
