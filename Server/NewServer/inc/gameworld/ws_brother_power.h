#pragma once
#include "ws_brother.h"
#include <array>
#include <cstdint>

namespace cqyh::brother::power {
// brother_power.txt stores (spell, current level, next tier) for each
// of the eight effects. Only the middle value grants an effect.
struct Tier {
    int threshold, score;
    std::array<int,8> ranks;
};
inline constexpr Tier tiers[] = {
    {     0,   8, {1,1,0,0,0,0,0,0}},
    {  4000,  21, {2,2,1,0,0,0,0,0}},
    { 15000,  34, {3,3,1,1,0,0,0,0}},
    { 30000,  57, {4,4,2,1,1,1,0,0}},
    { 50000,  85, {5,5,2,2,2,2,1,0}},
    { 90000, 118, {6,6,3,2,3,3,2,1}},
    {150000, 141, {7,7,3,3,4,4,2,1}}
};
inline constexpr const char8_t* names[]={u8"",u8"萍水相逢",u8"志同道合",u8"形影不离",u8"肝胆相照",u8"情同手足",u8"患难与共",u8"刎颈之交"};
struct Benefits {
    int level,score,experiencePercent,hp;
    int magicMin,magicMax,physicalMin,physicalMax;
    int magicResistance,physicalResistance,holyMax,attackMax;
};
constexpr Benefits ForPoints(int total){
    // spell_var.txt, 19000..19007. Zero rank means locked even if the
    // level-zero preview text describes the first available rank.
    constexpr int experience[]={0,2,4,6,8,10,12,15};
    constexpr int hp[]={0,10,20,40,60,80,100,120};
    constexpr int lower[]={0,0,0,1},upper[]={0,1,2,2};
    constexpr int resistance[]={0,30,50,70,100};
    int level=0;
    for(const auto& row:tiers)if(total>=row.threshold)++level;
    if(!level)return {};
    const auto& row=tiers[level-1];
    const auto& rank=row.ranks;
    return {level,row.score,experience[rank[0]],hp[rank[1]],
            lower[rank[2]],upper[rank[2]],lower[rank[3]],upper[rank[3]],
            resistance[rank[4]],resistance[rank[5]],rank[6],rank[7]};
}
inline Benefits Active(CRole* role){
    // The roster is authoritative. There is no saved buff, timer or stale
    // per-team membership flag to clear on a transfer, exit or scene change.
    return role && Together(role) ? ForPoints(Total(role)) : Benefits{};
}
constexpr std::int64_t MonsterExperience(std::int64_t base,const Benefits& bonus){
    // Input is the already capped, positive monster share (at most UINT32_MAX).
    const auto improved=base+base*bonus.experiencePercent/100;
    return improved>UINT32_MAX?UINT32_MAX:improved;
}
}
