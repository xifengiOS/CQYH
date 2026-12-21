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
    for(int id:r.item)if(id)b.push_back(id);
   }
   assert(a==b);
  }
 }
 puts("PASS 100 models x 10000 roll boundaries, inherited slots, gold, potions");
}
