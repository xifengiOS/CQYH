// Compile with MSVC /std:c++20 /utf-8 /EHsc. Include this directory,
// inc/gameworld and src/gameworld/object, in that order.
// All roles, inventory and the reports directory belong to this test process.
#ifdef NDEBUG
#error Assertions are required for this executable.
#endif
#define NOMINMAX
#include <windows.h>
#include <cassert>
#include <map>
#include <string>
#include <vector>
#include <filesystem>
#include <iomanip>
#include <fstream>
#include <algorithm>
#include <iostream>
using namespace std;
constexpr int errSuccess=1,errNpcNotFound=2,errItemCannotUse=3,CMS_STALL=9,ITEMLOG_EXCHANGE=1,ITEMLOG_QUEST_REWARD=2,MONEYTYPE_02=1,MONEYLOG_EXCHANGE=2,qatNpc=1,nqElite=7,cltTvShow=1,CONSLOT_COUNT=2,CONSLOT_DEFAULT=0,CONSLOT_RESOURCE=1,BINDTYPE_BINDED=1,ITEMLOG_UPGRADE_SOUL=1,MONEYLOG_COMPOSE=1;
#define CRI(...) assert(false)
enum {rsPlaying=1,estStatic=1,estLine=2,COOLDOWN_SPELL=1,GAME_FPS=16,GRID_WIDTH=32,cltNormal=1};
int MakeCoolDownID(int,int id){return id;}
struct CSceneFileMgr{
 static CSceneFileMgr& GetInstance(){static CSceneFileMgr v;return v;}
 CSceneFileMgr* GetStaticData(int){return this;}
 bool GetNearestAvailablePos(int,int,int,int,int,INT32 pos[][3]){return true;}
};
int ticks=1800000000;
int roll=0;
int g_Random(int limit){assert(limit==10000);return roll;}
struct Scene{
 int nType=estStatic,nMinPlayerLevel=0,nMaxPlayerLevel=0,nMinPortalLevel=0,nMaxPortalLevel=0;
 bool bCannotBeRecalled=false,bCannotUseScroll=false;
 Scene* GetSceneData(){return this;}int GetSceneID(){return 11;}
 int id=147;int GetSceneTempID(){return id;}} zone;
using CScene=Scene;
struct CNpc{
 int nTemplateID;UINT32 GetObjID(){return nTemplateID+10000;}
 CNpc* GetNpcData(){return this;}Scene* GetScene(){return &zone;}
 bool IsPet(){return false;}bool IsSummoned(){return false;}int GetHostID(){return 0;}bool IsDead(){return true;}int GetQuality(){return nqElite;}
};
struct Item {struct {int m_nTemplateID,m_nCurDur,m_byBindType;}m_iteminfo;};
struct CItemBag{
 int DeleteItemPos(int c,int i,int count,int reason,int tag){return DeleteItemId(GetItem(c,i)->m_iteminfo.m_nTemplateID,count,reason,false,tag);}
 int gold=0;bool full=false,deny=false;map<int,Item> items;
 void GetContainerSizes(UINT8* s){s[0]=UINT8(items.size());}
 Item* GetItem(int c,int n){auto t=items.begin();advance(t,n);return &t->second;}
 int GetItemCount(int i,bool=false){return items[i].m_iteminfo.m_nCurDur;}
 int GetFreeSlots(int){return !full;}
 int GetMoney(int,int=0){return gold;}
 int AddMoney(int,int n,int,int){gold+=n;return 1;}
 int SubMoney(int,int n,int,int){if(gold<n)return 0;gold-=n;return 1;}
 int DeleteItemId(int id,int n,int,bool,int){if(GetItemCount(id)<n)return 0;items[id].m_iteminfo.m_nCurDur-=n;return 1;}
 int AddItem(int id,int n,int,int,bool b){
    if(deny&&id==10111)return 0;
    auto& a=items[id].m_iteminfo;a.m_nTemplateID=id;a.m_nCurDur+=n;a.m_byBindType=b;return 1;
 }
};
struct CRole {
 int GetPow(){return 1500;}int GetSceneID(){return zone.GetSceneID();}
 int GetState(){return rsPlaying;}bool IsLoading(){return false;}bool IsInJump(){return false;}
 int GetForbidChatTime(){return 0;}
 int GetX(){return 1;}int GetY(){return 1;}int GetZ(){return 1;}int GetFaceDirection(){return 1;}
 bool JumpTo(int,int,int,int){return true;}
 UINT32 id;int vars[2100]{};int last=2034,active=0,level=55,team=4;
 string msg;CItemBag bag;
 UINT32 GetObjID(){return id;}UINT32 GetSessionID(){return id;}
 int GetServerGroup(){return 123;}int GetLevel(){return level;}int GetClass(){return 6;}int GetSex(){return 1;}
 const char* GetName(){return id==1?"qa1":"qa2";}
 int GetVariable(int i){return vars[i];}void SetVariable(int i,int v){vars[i]=v;}
 CItemBag* GetItemBag(){return &bag;}int CanInteract(CNpc*){return 1;}
 Scene* GetScene(){return &zone;}int GetTeamID(){return team;}
 bool IsDead(){return false;}int GetMoveState(){return 0;}
 int GetDungeonEnterCount(int){return 1;}CRole* GetTrade(){return this;}bool IsTrading(){return false;}
 void Say(int,int,const char*){}CRole& GetQuestList(){return *this;}
 bool IsQuestCompleted(int i){return i<=last;}CRole* GetAcceptedQuest(int i){return i==active?this:nullptr;}
 int CanAbandon(int i){return i==active;}int Abandon(int i){assert(i==active);active=0;return 1;}
 int CanAccept(int i,int,int){return !active&&i==last+1;}int Accept(int i){active=i;return 1;}
 int CanComplete(int i){return active==i&&vars[1067]>=(i==2035?500:i==2036?3000:6000);}
 int Complete(int i,int){assert(CanComplete(i));last=i;active=0;return 1;}
}a{1},b{2};
struct Team{UINT32 dwRoleID;int GetMaxMemberCount(){return 2;}Team GetMemberTable(int i){return {UINT32(i+1)};}} all;
struct CGameWorld {
 static CGameWorld& GetInstance(){static CGameWorld game;return game;}
 int GetGameTime(){return ticks;}int GetTimeZone(){return 0;}
 Team* FindTeam(int id){return id?&all:nullptr;}
 bool JumpTo(CRole*,int,int,int,int,int,int){return true;}
 CRole* FindRole(UINT32 id){return FindValidRole(id);}
 CRole* FindValidRole(UINT32 id){return id==1?&a:id==2?&b:nullptr;}
};
struct CCliMessageHandler{
 static CCliMessageHandler& GetInstance(){static CCliMessageHandler h;return h;}
 void DoLearnSpell(CRole*,int,int){}void DoAddCooldown(CRole*,int,int){}void DoRemoveSpell(CRole*,int){}
 void DoChatMessage(int,const char*,int,unsigned,int,const char*,int){}
 void DoAbandonQuest(CRole*,int){}void DoDLAbandonQuest(CRole*,int){}
 void DoSaveRole(CRole*,int){}void DoDLCompleteQuest(CRole*,int){}void DoUpdateRoleVariable(CRole*,int){}
 BOOL DoWsAppearance(CRole*,UINT16,const char*,UINT32,BOOL){return TRUE;} void DoOpenDialog(CRole* r,int,const char* m){r->msg=m;}
};
#include "ws_brother.h"
#define _ROBOT
#include "ws_brother.inc"
namespace cqyh::brother::guard {void Cancel(CRole*){} bool Apply(CRole*,CRole*,int){return true;}}
namespace cqyh::sworn_assist{
 bool Summon(CRole*,unsigned,const string&,int){return false;}
 void Dismiss(CRole*,unsigned){}
 string Capture(CRole*){return "S1,1,";}
}
#include "ws_brother_actions.inc"
#include "ws_gem_npc.inc"
int main(){
 using namespace cqyh;
 const auto dir=filesystem::temp_directory_path()/("cqyh-r8-check-"+to_string(GetCurrentProcessId()));
 assert(filesystem::create_directory(dir));const auto root=filesystem::current_path();filesystem::current_path(dir);
 CNpc npc{4811},yin{6194};
 auto link=[&](CRole& r,int op){int rc=0;assert(brother::Select(&r,&npc,877000+op,rc)&&rc==1);};
 link(a,11);assert(!brother::Members(&a));
 a.bag.AddItem(80013,1,1,0,0);link(a,11);link(a,3);link(b,4);assert(brother::Same(&a,&b));
 {
  auto book=brother::ledger::Read(&a);const auto before=*book;
  auto panel=[](CRole& who,unsigned op,UINT32 id=0){
    unsigned char request[6]{};memcpy(request,&op,2);memcpy(request+2,&id,4);
    brother::PanelAction(&who,request,id?6:2);
  };
  panel(a,528);panel(b,528);
  const auto group=book->at(1).society;
  panel(b,672);assert(brother::Same(&a,&b));
  panel(a,673,2);assert(book->at(2).society==group&&book->at(1).leader==2);
  panel(b,673,1);assert(book->at(2).society==group);
  panel(a,672);assert(brother::Same(&a,&b));
  a.active=2035;b.active=2037;b.last=2036;
  panel(b,672);assert(!brother::Members(&a)&&!brother::Members(&b));
  assert(!a.active&&!b.active&&b.last==2036);
  b.active=2037;brother::Enter(&b);assert(!b.active&&b.last==2036);
  b.active=1234;brother::Enter(&b);assert(b.active==1234);
  b.active=0;b.last=2034;
  link(a,0);assert(a.msg.find("剩余 24小时00分00秒")!=string::npos&&a.msg.find("877001")==string::npos);
  a.bag.AddItem(80013,1,1,0,0);
  ticks+=86399;link(a,11);assert(a.msg.find("0小时00分01秒")!=string::npos&&a.bag.GetItemCount(80013)==1);
  ++ticks;link(a,11);assert(brother::Members(&a)==1&&a.bag.GetItemCount(80013)==0);
  link(a,49);assert(a.msg.find("877050")!=string::npos&&a.active==0);
  link(a,9);link(a,12);ticks-=86400;
  cout<<"PASS quest cleanup, offline repair, unrelated quest retained, 24h countdown and fresh recreation\n";
  brother::ledger::realms.clear();book=brother::ledger::Read(&a);assert(book->at(1).until==ticks+172800&&!book->at(2).leader);
  *book=before;
  panel(a,670,2);assert(brother::Members(&a)==1&&!brother::Members(&b));
  *book=before;
  panel(b,671);assert(brother::Members(&a)==1&&!brother::Members(&b));
  *book=before;
  link(a,12);assert(brother::Same(&a,&b));link(a,9);link(a,0);link(a,12);assert(brother::Same(&a,&b));
  link(a,9);link(a,12);assert(!brother::Members(&a)&&!brother::Members(&b));
  *book=before;
  book->at(1).points=30000;
  auto& realm=brother::ledger::realms[123];realm.Index();
  a.vars[1068]=brother::flags::Activate(brother::flags::Write(0,1,0,3),1);
  auto call=[&](){brother::CastFlag(&a,19008,a.id);return stoi(b.msg.substr(b.msg.find("SO:88")+3));};
  int token=call();brother::AnswerCall(&b,token+1);brother::AnswerCall(&b,token);assert(brother::FlagCharges(&a,1)==3);
  ticks+=32;token=call();ticks+=32;brother::AnswerCall(&b,token);assert(brother::FlagCharges(&a,1)==3);
  token=call();brother::AnswerCall(&b,token);brother::AnswerCall(&b,token);assert(brother::FlagCharges(&a,1)==2);
  int ready=book->at(1).ready[0];assert(ready==ticks+21600);
  brother::ledger::realms.clear();book=brother::ledger::Read(&a);assert(book->at(1).ready[0]==ready);
  *book=before;a.vars[1068]=0;brother::ledger::realms[123].Index();
  cout<<"PASS transfer, leader checks, leave, remove, multi disband, confirm/cancel, expiry, replay, reload, persisted CD\n";
  auto page=[&](CRole& c,int op){
   link(c,op);assert(c.msg.size()<700);
   int lines=1,choices=0;
   for(size_t i=0;(i=c.msg.find("<br>",i))!=string::npos;i+=4)++lines;
   for(size_t i=0;(i=c.msg.find("<#SO:",i))!=string::npos;i+=5)++choices;
   assert(lines<=4&&choices<=4);
   assert(count(c.msg.begin(),c.msg.end(),'\n')==0);
  };
  for(int id=2035;id<=2037;++id) {
   a.last=id-1;a.active=0;
   for(int progress: {0,brother::journal::Required(id)-1,brother::journal::Required(id),10000000}){
    (*book)[1].points=progress;
    a.active=0;page(a,49);
    assert(a.msg.find(to_string(877050+id-2035))!=string::npos);
    a.active=id;page(a,49);
    assert((a.msg.find(to_string(877053+id-2035))!=string::npos)==(progress>=brother::journal::Required(id)));
   }
  }
  a.last=2037;a.active=0;page(a,49);
  assert(a.msg.find("877055")==string::npos);
  a.vars[1885]=999;a.vars[1890]=4;page(a,56);
  for(int k=3;k<=10;k++){
   auto& row=(*book)[k];row=book->at(2);row.name=string(12-to_string(k).size(),'W')+to_string(k);row.points=10000000;
  }
  page(a,0);page(a,57);page(b,57);page(b,58);
  assert(b.msg.find("877009")==string::npos);
  for(int k=0;k<5;k++){
   page(a,k==0?6:60+k);
   assert(a.msg.find(to_string(k+1)+"/5")!=string::npos);
   page(a,k==0?8:70+k);
   assert(a.msg.find(to_string(877030+2*k))!=string::npos);
  }
  *book=before;a.last=2034;a.active=0;a.vars[1885]=0;a.vars[1890]=0;
 }
 {
  auto &bag=a.bag;auto before=bag;bag.items.clear();bag.gold=20000000;
  bag.AddItem(21001,15,1,0,false);bag.AddItem(110011,12,1,0,false);bag.AddItem(22002,1,1,0,false);
  unsigned char slots[]={0,0,2,255,255,255,255,255,255,255};int rc=0;
  auto flag=[&](int op){assert(brother::RunFlag(&a,nullptr,877100+op,rc,slots));};
  flag(12);assert(bag.gold==20000000);slots[1]=1;
  flag(12);assert(bag.gold==19900000&&brother::FlagCharges(&a,2)==2);
  flag(12);assert(bag.gold==19900000&&bag.GetItemCount(21001)==5&&bag.GetItemCount(110011)==2);
  bag.AddItem(22002,1,1,0,false);bag.AddItem(21001,300,1,0,false);bag.AddItem(110011,2000,1,0,false);bag.AddItem(110006,20,1,0,false);
  slots[3]=3;flag(42);assert(brother::FlagQuality(&a,2)==1&&bag.gold==17900000);
  bag=before;a.vars[1068]=0;
 }
 link(a,49);assert(a.msg.find("877050")!=string::npos);link(a,50);link(a,53);assert(a.last==2034);
 for(int i=0;i<60;++i){
   assert(brother::CreditWine(&a,&b));
   if(i==4||i==29||i==59){int k=i==4?0:i==29?1:2;
    link(a,53+k);assert(a.last==2035+k);link(a,53+k);assert(!a.active);if(k!=2)link(a,51+k);
   }
 }
 brother::ledger::realms.clear();brother::Enter(&b);assert(brother::Same(&a,&b)&&b.vars[1067]==6000);
 CNpc monster{2422};for(int i=0;i<1000;++i)brother::Kill(&b,&monster);
 assert(b.vars[1067]==6010);zone.id=229;for(int i=0;i<5;++i)brother::Kill(&b,&monster);
 assert(b.vars[1067]==6020);zone.id=147;
 brother::TeamAward(&b,4);assert(b.vars[1067]==6070);link(b,10);link(b,12);assert(!brother::Same(&a,&b)&&!b.vars[1067]&&!b.vars[1885]&&!b.vars[1890]);
 auto gem=[&](int op){int rc=0;assert(gems::Select(&a,&yin,878000+op,rc)&&rc==1);};
 auto& bag=a.bag;
 bag.gold=5000000;gem(100);gem(300);assert(bag.gold==5000000);
 bag.AddItem(10110,10,1,0,0);bag.full=true;gem(100);gem(300);assert(bag.gold==5000000&&bag.GetItemCount(10110)==10);
 bag.full=false;roll=9999;gem(100);gem(300);assert(bag.gold==0&&bag.GetItemCount(10110)==0&&bag.GetItemCount(10111)==0);
 bag.AddItem(10110,10,1,0,0);bag.AddItem(91117,30,1,0,1);bag.gold=10000000;
 bag.deny=true;gem(100);gem(204);gem(330);assert(bag.gold==10000000&&bag.GetItemCount(10110)==10&&bag.GetItemCount(91117)==30);
 bag.deny=false;gem(100);gem(204);gem(330);gem(330);assert(bag.gold==5000000&&bag.GetItemCount(10111)==1&&bag.items[10111].m_iteminfo.m_byBindType==1);
 for(int i=0;i<gems::Count;++i){
   auto rec=gems::Recipes[i];bag.items.clear();bag.gold=5000000;bag.AddItem(rec.input,10,1,0,0);roll=999;
   gem(100+i);gem(300+i*31);assert(bag.gold==0&&bag.GetItemCount(rec.input)==0&&bag.GetItemCount(rec.output)==1);
 }
 filesystem::current_path(root);filesystem::remove(dir/"reports/ws-brother-123.txt");filesystem::remove(dir/"reports");filesystem::remove(dir);
 cout<<"PASS two simulated roles, persisted oath, wine, kills, team, milestone dispatch, quit; 16 gem transactions, failed roll, missing items, full bag, rollback, bound result, replay\n";
}
