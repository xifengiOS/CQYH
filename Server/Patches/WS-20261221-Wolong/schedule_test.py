# Run from the repository root. Compile the generated simulate.cpp as C++20
# with Server/NewServer/src/gameworld/object on the include path.
from pathlib import Path
import sys
d=Path(sys.argv[1])
g=Path('Server/NewServer/src/gameworld')
def read(f):return f.read_text('utf8')
t=read(g/'object/ws_wolong.inc')
src="""#include <cassert>
#include <cstdio>
#include <array>
#include <algorithm>
#include <ctime>
#include <unordered_map>
#define INF(...) ((void)0)
using BOOL=bool;using UINT64=unsigned long long;
constexpr int GAME_FPS=16,TRUE=1,edstRuning=1;
int g_Random(int n){return rand()%n;}
int notice[2]{};
namespace cqyh::world_boss {void Announce(int id,int scene,unsigned npc){
 assert(scene==140 && (id==4298||id==4299)&&npc);
 ++notice[id-4298];
}}
namespace cqyh::wolong {
struct NPC {unsigned id;int nTemplateID;bool dead;
 unsigned GetObjID(){return id;}bool IsDead(){return dead;}NPC* GetNpcData(){return this;}};
bool IsHuman(NPC* p){return p!=nullptr;}
std::unordered_map<unsigned,NPC> pool;
struct CScene{
 int GetSceneTempID(){return 140;}int GetSceneID(){return 1;}int GetState(){return 1;}
 NPC* SpawnNpc(int t,int,int,int,int,int,void*){auto id=unsigned(pool.size()+1);return &(pool[id]={id,t,false});}
} scene;
struct CGameWorld{
 static CGameWorld& GetInstance(){static CGameWorld w;return w;}
 long long now=0;time_t stamp=0;
 auto GetGameFrame(){return now;}auto GetGameTime(){return stamp;}
 void TraverseScene(auto visit){visit(1,&scene);}
 NPC* FindNpc(unsigned id){return &pool.at(id);}
};
struct CSceneFileMgr{
 static CSceneFileMgr& GetInstance(){static CSceneFileMgr m;return m;}
 auto GetStaticData(int){return this;}
};
""" + t[t.index('struct Cell'):t.index('int range(')] + """
bool open(CSceneFileMgr*,const Cell&,int (&)[1][3]){return true;}
""" + t[t.index('void Tick()'):t.index('void Cancel(')] + """
void run(){
 auto& w=CGameWorld::GetInstance();
 auto step=[&](int day,int hr,int min,int sec){
 std::tm time{};time.tm_year=126;time.tm_mon=11;time.tm_mday=day;time.tm_hour=hr;time.tm_min=min;time.tm_sec=sec;
 w.stamp=mktime(&time);w.now=static_cast<long long>(w.stamp)*GAME_FPS;Tick();};
 for(int i=0;i<18;i++)step(20,8,59,i);
 assert(pool.size()==490);
 for(int i=0;i<60;i++)step(20,9,0,i);
 assert(pool.size()==492 && notice[0]==1 && notice[1]==1);
 pool[slots[0].id].dead=true;step(20,9,1,0);step(20,10,0,56);assert(pool.size()==492);
 step(20,10,1,0);assert(pool.size()==493);
 step(20,21,0,0);assert(notice[0]==1&&notice[1]==1);
 pool[slots[490].id].dead=true;
 step(20,21,0,12);assert(pool.size()==493);
 step(21,9,0,0);assert(pool.size()==494 && notice[0]==2 && notice[1]==1);
 pool[slots[491].id].dead=true;step(21,21,0,0);
 assert(pool.size()==495 && notice[0]==2 && notice[1]==2);
 puts("PASS 490, one hour respawn, 09/21, skip living, same minute duplicate, independent notices");
}
}
int main(){cqyh::wolong::run();}
"""
(d/'simulate.cpp').write_text(src,'utf8')
