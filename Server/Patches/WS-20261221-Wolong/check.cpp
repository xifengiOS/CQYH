#include "ws_wolong_rewards.h"
#include <cassert>
#include <cstdio>
#include <vector>
#include <algorithm>
using namespace cqyh::wolong;
int main(){
 int rates[]={4000,2000,1000,100,100,100,100,50};
 for(int i=0;i<100;i++){
  int tier=i/14,who=i==98?0:i==99?11:i%14;
  const auto& m=models[i];
  constexpr int lo[]={54,54,54,54,68,81,108,135};
  constexpr int hi[]={90,90,90,90,113,135,180,225};
  assert(m.lo==lo[tier] && m.hi==hi[tier] && m.item[0]);
  struct { unsigned char m_byLevelupTimes,m_byLevelupPhyPoint,m_byLevelupMagPoint,m_byLevelupTaoPoint; } weapon{};
  EquipWeapon(weapon,m.job);
  assert(weapon.m_byLevelupTimes==9 && weapon.m_byLevelupPhyPoint+weapon.m_byLevelupMagPoint+weapon.m_byLevelupTaoPoint==9);
  assert(m.wing==(i==98?39523:i==99?39518:0));
  assert(m.rate==rates[tier] && m.job==who/2 && m.sex==1+who%2);
  for(int n=0;n<10000;n++){
   std::vector<int> a,b;
   int h=0,p=0,g=0;
   Rewards(i,[&](int limit){return n%limit;},[&](int item,int count){
     if(item==0){assert(count==1000);++g;}
     else if(item==353||item==352){assert(count==1);(item==353?h:p)++;}
     else {assert(count==1);a.push_back(item);}
   });
   assert(g==5 && h==1+n%10 && p==1+n%10 && a.size()+5+p+h<=MaxDrops);
   for(int t=tier;t>=0;t--)if(n<rates[t]){
    const auto& r=models[t==7?i:t*14+who];
    for(int k=0;k<18;k++)if(r.item[k] && (k!=0 || n<rates[t]*3/10))b.push_back(r.item[k]);
   }
   assert(a==b);
  }
 }
 puts("PASS 100 models x 10000 roll boundaries, 30% weapon scaling, inherited slots, gold, potions");
}
