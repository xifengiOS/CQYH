#pragma once
#include "ws_wolong_models.h"
namespace cqyh::wolong {
constexpr int MaxDrops=25+8*18;
template<class Random, class Emit>
void Rewards(int index,Random random,Emit emit){
    if(index<0||index>=100)return;
    // Both potion templates have a stack capacity of one.
    const int healing=1+random(10), solar=1+random(10);
    for(int i=0;i<healing;++i)emit(353,1);
    for(int i=0;i<solar;++i)emit(352,1);
    for(int i=0;i<5;++i)emit(0,1000);
    // Every occupied slot gets its own roll. Master -> male warrior, lady -> female spear.
    for(int row=index;row>=0;row=row==99?95:row-14){
        const auto& model=models[row];
        for(int id:model.item)if(id && random(10000)<model.rate)emit(id,1);
    }
}
}
