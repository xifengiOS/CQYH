// Standalone C++20 test. Include Server/NewServer/inc/gameworld.
#include "ws_brother_power.h"
#include <cstdlib>
#include <cstdio>

class CRole {
public:
    bool together;
    int total;
};
namespace cqyh::brother {
bool Together(CRole* role){return role->together;}
int Total(CRole* role){if(!role->together)std::abort();return role->total;}
}
using namespace cqyh::brother::power;
constexpr bool Equal(Benefits a,Benefits b){
    return a.level==b.level&&a.score==b.score&&a.experiencePercent==b.experiencePercent&&
        a.hp==b.hp&&a.magicMin==b.magicMin&&a.magicMax==b.magicMax&&
        a.physicalMin==b.physicalMin&&a.physicalMax==b.physicalMax&&
        a.magicResistance==b.magicResistance&&a.physicalResistance==b.physicalResistance&&
        a.holyMax==b.holyMax&&a.attackMax==b.attackMax;
}
// Independent, fully expanded client values, in contrast to the rank lookup.
constexpr Benefits expected[]{
    {},{1,8,2,10,0,0,0,0,0,0,0,0},{2,21,4,20,0,1,0,0,0,0,0,0},
    {3,34,6,40,0,1,0,1,0,0,0,0},{4,57,8,60,0,2,0,1,30,30,0,0},
    {5,85,10,80,0,2,0,2,50,50,1,0},{6,118,12,100,1,2,0,2,70,70,2,1},
    {7,141,15,120,1,2,1,2,100,100,2,1}
};
constexpr int gates[]{0,4000,15000,30000,50000,90000,150000};
constexpr bool CheckBounds(){
    for(int i=0;i<7;++i){
        if(!Equal(ForPoints(gates[i]-1),expected[i])||!Equal(ForPoints(gates[i]),expected[i+1]))return false;
        if(MonsterExperience(10000,ForPoints(gates[i]))!=10000+100*expected[i+1].experiencePercent)return false;
    }
    return Equal(ForPoints(100000000),expected[7])&&MonsterExperience(UINT32_MAX,expected[7])==UINT32_MAX;
}
static_assert(CheckBounds());
int main(){
    CRole role{true,0};
    if(!Equal(Active(nullptr),expected[0]))return 1;
    for(int score=0;score<=150001;++score){
        int level=0;for(int threshold:gates)level+=score>=threshold;
        role.total=score;
        for(bool together:{true,true,false,false,true}){
            role.together=together;
            if(!Equal(Active(&role),expected[together?level:0]))return 2;
        }
    }
    std::puts("Brotherhood power: seven tiers, all thresholds, EXP cap and repeated join/leave passed");
}
