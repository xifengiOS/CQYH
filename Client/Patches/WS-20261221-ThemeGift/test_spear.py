from pathlib import Path
import sys
src=Path("Server/NewServer/src/gameworld/object/ws_wolong.inc").read_text(encoding="utf-8-sig")
out=Path(sys.argv[1])
tables=[Path(sys.argv[2]),Path(sys.argv[3])]
for table in tables:
 b=table.read_bytes()
 rows=[s.split('\t') for s in b.decode('utf-16' if b.startswith(b'\xff\xfe') else 'utf-8-sig').splitlines()]
 for sid,parent in [(1600,1203),(1601,1203),(1602,1208),(1603,1210),(1604,1210)]:
  assert any(len(r)>75 and r[2]==str(sid) and r[6]=='0' and r[9]==str(parent) for r in rows),sid
  assert any(len(r)>75 and r[2]==str(parent) and r[6]=='0' and r[73]==('0' if parent==1203 else '10000') for r in rows)
print('PASS both spell tables and all attack phases')
def block(a,b):return src[src.index(a):src.index(b,src.index(a))]
code=r"""
#include "ws_wolong_models.h"
#include <map>
#include <vector>
#include <cassert>
#include <cstdio>
#include <algorithm>
#define INF(...) ((void)0)
using namespace cqyh::wolong;
constexpr int GAME_FPS=16, GRID_WIDTH=1, CMS_MOVE=1,CMS_RUN=2,CMS_WALK=3,errSuccess=1,FALSE=0;
int g_GetMirDirection8(int,int,int,int){return 1;}
struct CSpell{int id;};
struct CSpellConfig{
 static CSpellConfig& GetInstance(){static CSpellConfig c;return c;}
 CSpell* FindSpellTemplate(int id,int,int){static CSpell data[2000];assert(id<2000);data[id].id=id;return &data[id];}
};
struct Aura{int source; int GetSpellID(){return source;}bool NeedRemove(){return false;}};
struct CCharacter{int GetX(){return 1;} int GetY(){return 1;} int GetZ(){return 1;}};
struct CNpc:CCharacter{
 int nTemplateID,now=0,rotations=0,chase=0;
 CNpc* GetNpcData(){return this;}
 int GetMoveState(){return 0;} int GetDestX(){return 0;}int GetDestY(){return 0;}
 void MoveTo(int,int){++chase;} bool Stand(bool){return true;}
 bool RotateToMirDir8(int,int){++rotations;return true;}
 std::map<int,Aura> buffs;std::map<int,int> ready;
 std::vector<int> hits;
 Aura* GetFirstAura(int id){return buffs.count(id)?&buffs[id]:nullptr;}
 bool IsSpellCooldownReady(CSpell* p){return now>=ready[p->id];}
 int CastSpell(CSpell*p,CCharacter*,int,int,int){
  int id=p->id;assert(IsSpellCooldownReady(p));
  if(id==1203||id==1208||id==1210||id==1215){
   int key=id==1203?12030:id==1210?(buffs.count(12060)?12100:12101):12080;
   assert(!buffs.count(key));buffs[key]={id};
   if(id!=1203)ready[id]=now+160;
   return 1;
  }
  if(id==1600){assert(buffs.count(12030));buffs[12031]={1203};}
  if(id==1601)assert(buffs.erase(12031));
  if(id==1602||id==1607)assert(buffs.erase(12080));
  if(id==1603||id==1604)assert(buffs.erase(id==1603?12100:12101));
  hits.push_back(id);return 1;
 }
};
bool IsHuman(CNpc*){return true;}
"""+block('struct Mind {','std::unordered_map<unsigned,Mind>')+block('struct Move {','unsigned Target(unsigned id)')+r"""
void tick(CNpc*n,Mind&brain,int distance){
 CCharacter victim;auto* target=&victim;
 const auto now=n->now;
 const int type=n->nTemplateID-4200;const auto&m=models[type];
 const auto& learned=books[type<98?m.job:type-91];
"""+block(' const bool lancer=m.job==5;', 'void Look(CNpc* n,CRole* viewer)')+r"""
int main(){
 int forms=0;
 for(int row=0;row<100;++row)if(models[row].job==5){
  ++forms;
  for(int stance=0;stance<2;stance++){
   CNpc n{};n.nTemplateID=4200+row;Mind b{};
   if(stance)n.buffs[12060]={1206};
   for(int id:{1203,1208,1210,1600,1601,1602,1603,1604})assert(Known(&n,5,id));
   if(row!=99){tick(&n,b,2);assert(n.hits.empty()&&n.buffs.size()==stance&&n.chase==1);}
   for(int i=0;i<120;i++){n.now=int(b.next);tick(&n,b,1);}
   assert(n.hits.size()>40&&n.rotations>=int(n.hits.size()));
   assert(n.hits[0]==1600&&n.hits[1]==1602&&n.hits[2]==(stance?1603:1604));
   int core=0;for(int id:n.hits)core+=id>=1600&&id<=1604;
   assert(4*core>=3*int(n.hits.size()));
   if(row!=99)assert(core==int(n.hits.size()));
  }
 }
 assert(forms==15);
 puts("PASS 14 normal spear forms and lady, both stances, 3600 turns, readiness, distance and facing");
}
"""
(out/'spear_test.cpp').write_text(code,encoding='utf-8-sig')
