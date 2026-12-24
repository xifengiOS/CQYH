#pragma once
namespace cqyh::boss_rewards {
constexpr bool SocketBoss(int npc) {
    switch(npc) {
        case 5306: case 2708: case 5751: case 2520: case 5761:
        case 5273: case 5657: case 5283: case 2542: case 2753: case 2730:
            return true;
        default: return false;
    }
}
inline constexpr int MinStones=3, MaxStones=5, MaxSocketDrops=2*MaxStones;
template<class Random, class Drop>
void SocketDrops(int npc, Random random, Drop drop) {
    if (!SocketBoss(npc)) return;
    constexpr int items[]={91115,91116};
    for(int id:items) {
        const int count=MinStones+random(MaxStones-MinStones+1);
        for(int n=0;n<count;++n) drop(id);
    }
}
}
