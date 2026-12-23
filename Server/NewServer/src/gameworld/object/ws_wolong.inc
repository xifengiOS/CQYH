#include "ws_wolong_models.h"
#include <array>
#include <ctime>
#include <unordered_map>
#include <algorithm>
#include "spell.h"
#include "aura_instance.h"

namespace cqyh::wolong {
namespace {
struct Cell {int x,y,z;};
constexpr Cell cells[]={
#include "ws_wolong_cells.inc"
};
struct Slot { unsigned id=0; long long due=0; int x=0,y=0; };
std::array<Slot,492> slots{};
struct Mind {long long next=0;int turn=0; unsigned target=0;int primed=0;unsigned runeSeen=0; int spearTurn=0, primaryHits=0; int wing=0, suit=0;};
std::unordered_map<unsigned,Mind> minds;
struct Trip {unsigned session;long long expires;};
std::unordered_map<unsigned,Trip> trips;
constexpr int copies[]={10,8,5,3,3,3,3};
constexpr int Fee=2000000;
int Distance(int x,int y,int a,int b){return (std::max)(std::abs(x-a),std::abs(y-b));}
int range(CCharacter* a,CCharacter* b){
 return Distance(int(a->GetX()/GRID_WIDTH),int(a->GetY()/GRID_WIDTH),int(b->GetX()/GRID_WIDTH),int(b->GetY()/GRID_WIDTH));
}
bool open(CSceneStaticData* data,const Cell& cell,int (&pt)[1][3]){
 return data && data->GetNearestAvailablePos(cell.x*GRID_WIDTH+GRID_WIDTH/2,cell.y*GRID_WIDTH+GRID_WIDTH/2,
     (cell.z+128)*POINT_PER_CM,1,1,pt)>0;
}
}
bool IsHuman(CNpc* n){
 return n && n->GetNpcData() && Template(n->GetNpcData()->nTemplateID) && n->GetScene() && n->GetScene()->GetSceneTempID()==140;
}
void Setup(CNpc* n){
 const int id=n->GetNpcData()->nTemplateID;
 if(!Template(id))return;
 const auto& m=models[id-4200];
 auto put=[&](int k,int v){n->GetAttrList().SetAttrA(n,k,v);};
 constexpr int low[]={catPhyAtk,catMagAtk,catStabAtk,catArcheryAtk,catTaoAtk,catPhyAtk,catMagAtk};
 constexpr int high[]={catMaxPhyAtk,catMaxMagAtk,catMaxStabAtk,catMaxArcheryAtk,catMaxTaoAtk,catMaxPhyAtk,catMaxMagAtk};
 for(int i=0;i<7;++i){put(low[i],0);put(high[i],0);}
 put(low[m.job],m.lo*2);put(high[m.job],m.hi*2);
 n->GetAttrList().AddAttrA(n,catCrit,static_cast<int>(RATE_MAX*30/100));
 put(catPhyDef,m.defmin);put(catMaxPhyDef,m.defmax);put(catMagDef,m.defmin);put(catMaxMagDef,m.defmax);
 put(catMaxHp,m.hp);put(catMaxMp,60000);put(catHpRecovery,0);put(catHpRecoveryTap,0);
}
void Tick(){
 auto& world=CGameWorld::GetInstance();
 const auto now=world.GetGameFrame();
 const std::time_t stamp=world.GetGameTime();
 std::tm local{};localtime_s(&local,&stamp);
 const bool window=(local.tm_hour==9||local.tm_hour==21)&&!local.tm_min;
 const int key=(local.tm_year*370+local.tm_yday)*24+local.tm_hour;
 static int last[2]={-1,-1};
 static long long next=0;
 if(now<next && (!window || (last[0]==key && last[1]==key)))return;
 CScene* scene=nullptr;
 auto visit=[&](UINT64,CScene* p)->BOOL {
  if(p->GetSceneTempID()==140 && (!scene || p->GetSceneID()<scene->GetSceneID()))scene=p;
  return TRUE;
 };
 world.TraverseScene(visit);
 auto* data=CSceneFileMgr::GetInstance().GetStaticData(140);
 if(!scene||!data||scene->GetState()!=edstRuning)return;
 int index=0,alive=0,added=0;
 next=now+GAME_FPS*3;
 for(int type=0;type<100;++type){
  const bool boss=type>=98;
  const int count=boss?1:copies[type/14];
  for(int i=0;i<count;++i){
   auto& slot=slots[index++];
   if(slot.id){
    auto* n=world.FindNpc(slot.id);
    if(IsHuman(n)&&!n->IsDead()&&n->GetNpcData()->nTemplateID==4200+type){
     if(boss&&window)last[type-98]=key;
     if(!boss)++alive;
     continue;
    }
    minds.erase(slot.id);slot.id=0;slot.due=now+3600LL*GAME_FPS;
   }
   if(boss){if(!window||last[type-98]==key)continue;}
   else if(now<slot.due || added>=42){if(!slot.due||now>=slot.due)next=now+GAME_FPS;continue;}
   for(int attempt=0;attempt<60;++attempt){
    const Cell cell=boss?cells[type-98]:cells[2+g_Random(int(std::size(cells))-2)];
    if(!boss && std::any_of(slots.begin(),slots.end(),[&](const Slot& s){return s.id&&Distance(cell.x,cell.y,s.x,s.y)<3;}))continue;
    int pt[1][3]{};
    if(!open(data,cell,pt))continue;
    auto* n=scene->SpawnNpc(4200+type,pt[0][0],pt[0][1],pt[0][2],0,0,nullptr);
    if(!n){next=now+GAME_FPS*3;return;}
    slot={n->GetObjID(),0,cell.x,cell.y};
    if(boss){
     last[type-98]=key;
     cqyh::world_boss::Announce(type+4200,140,slot.id);
     INF("[Wolong] boss=%d id=%u x=%d y=%d",type+4200,slot.id,cell.x,cell.y);
    }else ++added;
    break;
   }
  }
 }
 if(added)INF("[Wolong] regular=%d added=%d slots=%d",alive+added,added,index);
}
void Cancel(CRole* r){trips.erase(r->GetObjID());}
bool Transfer(CRole* r,CNpc* n){
 if(!n || !n->GetNpcData() || n->GetNpcData()->nTemplateID!=7119 || !r->GetScene() || n->GetScene()!=r->GetScene() ||
    r->CanInteract(n)!=errSuccess || r->IsLoading()||r->IsDead()||r->GetState()!=rsPlaying||r->GetTrade()->IsTrading()||
    r->GetMoveState()==CMS_STALL || r->GetScene()->GetSceneTempID()==140)return false;
 auto say=[&](const char8_t* s){return !!CCliMessageHandler::GetInstance().DoOpenDialog(r,n->GetObjID(),reinterpret_cast<const char*>(s));};
 if(r->GetLevel()<50)return say(u8"进入卧龙山庄需要达到50级。");
 if(r->GetItemBag()->GetMoney(MONEYTYPE_02)<Fee)return say(u8"金币不足，进入卧龙山庄需要200万金币。");
 int pt[1][3]{};
 if(!open(CSceneFileMgr::GetInstance().GetStaticData(140),{1098,605,43712},pt))return say(u8"卧龙山庄暂时无法进入。");
 auto& world=CGameWorld::GetInstance();
 trips[r->GetObjID()]={r->GetSessionID(),world.GetGameFrame()+60*GAME_FPS};
 if(!world.JumpTo(r,140,0,pt[0][0],pt[0][1],pt[0][2],r->GetFaceDirection())){
  Cancel(r);return say(u8"传送失败，未收取金币。");
 }
 return true;
}
void Arrive(CRole* r,CScene* s){
 auto trip=trips.extract(r->GetObjID());
 if(trip.empty()||trip.mapped().session!=r->GetSessionID()||s->GetSceneTempID()!=140||
    CGameWorld::GetInstance().GetGameFrame()>trip.mapped().expires)return;
 const int result=r->GetItemBag()->SubMoney(MONEYTYPE_02,Fee,MONEYLOG_TELEPORT_PLATFORM,7119);
 INF("[Wolong] entry role=%u fee=%d result=%d",r->GetObjID(),Fee,result);
 LOG_CHECK_ERROR(result==errSuccess);
}

// Visual only: keep the shared Giant template and combat modifiers intact.
// The native aura list supplies late observers with the same instance via WS71.
void MaintainGiant(CNpc* n){
 constexpr int giant=57310;
 constexpr int lifetime=3600*GAME_FPS;
 if(!IsHuman(n)||!IsLord(n->GetNpcData()->nTemplateID)||n->IsDead())return;
 auto* base=CSpellConfig::GetInstance().FindAuraTemplate(giant);
 if(!base)return;
 if(auto* active=n->GetFirstAura(giant)){
  if(active->GetRemainFrm()<60*GAME_FPS)active->ResetFrm(lifetime,0,TRUE);
  return;
 }
 CAura visual;
 base->CopyTo(&visual);
 visual.SetAttr(aatOnAppend,0);
 visual.SetAttr(aatDisplayGroup,adgGroupE);
 visual.SetAttr(aatDisplayValue,100);
 n->AppendAura(&visual,n,n->GetObjID(),nullptr,lifetime,1,0,0);
}

// Use the active attack phases, not the player's hotbar preparation toggles.
struct Move {int id, reach, rune=0; bool self=false;};
constexpr Move warrior[]={{1433,1},{1430,1},{1431,1},{1432,1},{1030,1}};
constexpr Move mage[]={{2533,8},{2537,8},{2531,8},{2539,8}};
constexpr Move rogue[]={{1541,7},{1536,3},{1530,1},{1539,1},{1535,1}};
constexpr Move archer[]={{2041,9},{2042,9},{2045,9},{2041,9},{2050,9}};
constexpr Move taoist[]={{3005,8},{3010,8},{3004,8}};
// Repel (1202) scans a 3x3 square around the caster, not the aim point.
// Lunge travels four tiles. Dragon Roar (1218) is a real ranged attack.
constexpr Move repel{1202,1};
// The three main attacks are melee phases. Keep the original book for
// learned skills, and the lady's secondary rotation for boss-only abilities.
constexpr Move spearMain[]={{1600,1},{1602,1},{1603,1}};
constexpr Move spear[]={repel,{1600,1},{1206,1},{1602,1},{1603,1},{1200,1}};
constexpr Move sorcerer[]={{3201,8},{3202,5},{3217,8}};
constexpr Move master[]={{1434,9,2},{1433,1,1},{1430,1},{1432,1},{1431,1},{1046,9,0,true},
 {1435,1},{1035,4},{1037,2},{1047,2,0,true},{1044,3},{1045,3},{1048,4},{1437,1},{1450,1},{1436,1},{1451,1},{1030,1}};
constexpr Move lady[]={repel,{1204,4},{1600,1},{1206,1},{1207,1},{1602,1},
 {1209,1,0,true},{1603,1},{1212,2},{1213,1},{1214,1},{1216,3},{1217,3},{1218,7},{1219,4},{1607,1},{1200,1}};
struct Book{ const Move* moves;int count; template<size_t N> constexpr Book(const Move(&a)[N]):moves(a),count(int(N)){} };
constexpr Book primarySpear=spearMain;
constexpr Book books[]={warrior,mage,rogue,archer,taoist,spear,sorcerer,master,lady};
// NPC spell books have no mutable player sets. Resolve only the templates
// granted to this loadout, including their preparation and attack phases.
int Mode(int id){
 switch(id){
 case 1430:return 1032;case 1431:return 1033;case 1432:return 1034;
 case 1433:return 1036;case 1434:return 1038;case 1435:return 1042;
 case 1436:return 1043;case 1437:return 1049;case 1450:return 1050;case 1451:return 1051;
 case 1600:case 1601:return 1203;case 1602:return 1208;
 case 1603:case 1604:return 1210;case 1607:return 1215;
 default:return 0;
 }
}
CSpell* Known(CNpc* npc,int job,int spell){
 if(!IsHuman(npc)||spell<=0)return nullptr;
 const int row=npc->GetNpcData()->nTemplateID-4200;
 if(models[row].job!=job)return nullptr;
 const auto& book=books[row<98?job:row-91];
 bool has=(job==5 && (spell==1601||spell==1604))||(row==98&&spell==1031)||(row==99&&(spell==1201||spell==1205||spell==1211));
 int rune=0;
 for(int i=0;i<book.count;++i){
  const auto& move=book.moves[i];
  if(move.id==spell||Mode(move.id)==spell){has=true;rune=move.rune;break;}
 }
 return has?CSpellConfig::GetInstance().FindSpellTemplate(spell,0,rune):nullptr;
}
unsigned Target(unsigned id){
 const auto it=minds.find(id);
 return it==minds.end()?0:it->second.target;
}
void Think(CNpc* n){
 if(!IsHuman(n)||n->IsDead()||!n->GetRegion()||!n->GetScene()->GetRoleCount())return;
 auto& world=CGameWorld::GetInstance();
 const int type=n->GetNpcData()->nTemplateID-4200;
 const auto& m=models[type];
 const auto& learned=books[type<98?m.job:type-91];
 const auto now=world.GetGameFrame();
 auto& brain=minds[n->GetObjID()];
 if(now<brain.next || n->IsCasting()||n->GetPendingSpell())return;
 auto valid=[&](CRole* r){return r && r->GetScene()==n->GetScene() && !r->IsLoading() && !r->IsHidden() &&
    !r->IsDead() && r->GetState()==rsPlaying && range(r,n)<=14 && !r->GetCCFlag().CheckFlag(cclInvincible) && n->CanAttack(r);};
 CRole* target=brain.target?world.FindValidRole(brain.target):nullptr;
 if(!valid(target)){
  target=nullptr;int nearest=11;
  auto see=[&](CRole* r)->BOOL{int dist=range(r,n);if(dist<nearest && valid(r)){target=r;nearest=dist;}return TRUE;};
  auto region=[&](CRegion* r)->BOOL{return r->TraverseRole(see);};
  n->GetRegion()->Traverse9Region(region);
  brain.target=target?target->GetObjID():0;
  if(n->GetAIProcessor())n->GetAIProcessor()->SetTargetID(brain.target);
 }
 if(!target){brain.next=now+GAME_FPS/2;return;}
 // Keep the existing grid pathfinder. A second traversable tile gives
 // a native run step; blocked or slowed actors still take a single step.
 constexpr int minimumRunningHp=10; // CCharacter::RunTo
 n->SetCanRun(n->GetHp()>=minimumRunningHp && !n->GetCCFlag().CheckFlag(cclSlowed));
 const auto distance=range(n,target);
 // A normal lancer closes to one tile. The lady retains her gap closer and
 // ranged spells. Give her one secondary turn after three primary attacks.
 const bool lancer=m.job==5;
 const bool primary=lancer && distance<=1 && (type!=99 || brain.primaryHits<3);
 const auto& book=primary?primarySpear:learned;
 int& turn=primary?brain.spearTurn:brain.turn;
 bool moving=n->GetMoveState()==CMS_MOVE||n->GetMoveState()==CMS_RUN||n->GetMoveState()==CMS_WALK;
 for(int t=0;t<book.count;++t){
  auto move=book.moves[(turn+t)%book.count];
  if(distance>move.reach)continue;
  // A mode is a toggle, not a strike. Reusing it while the buff is up
  // switches it off. Resolve the current sweep/stance phase before attacking.
  bool armed=false;
  if(lancer){
   auto active=[&](int id){auto* a=n->GetFirstAura(id);return a&&!a->NeedRemove()?a:nullptr;};
   if(move.id==1600){
    armed=active(12030)!=nullptr;
    if(armed && active(12031))move.id=1601;
   }else if(move.id==1602||move.id==1607){
    auto* mark=active(12080);
    if(mark && (mark->GetSpellID()==1215)!=(move.id==1607))continue;
    armed=mark!=nullptr;
   }else if(move.id==1603){
    if(active(12101)){armed=true;move.id=1604;}
    else armed=active(12100)!=nullptr;
   }
   if(Mode(move.id) && !armed){
    auto* toggle=Known(n,m.job,Mode(move.id));
    if(!toggle||!n->IsSpellCooldownReady(toggle))continue;
   }
  }
  auto* skill=CSpellConfig::GetInstance().FindSpellTemplate(move.id,0,move.rune);
  if(!skill || (lancer && !n->IsSpellCooldownReady(skill)))continue;
  if(moving){if(!n->Stand(FALSE))return;moving=false;}
  // Use the same eight-way turn as a player before WS94. A raw facing
  // assignment changes targeting but leaves observers facing the old way.
  if(distance>0){
   const int dir=g_GetMirDirection8(n->GetX()/GRID_WIDTH,n->GetY()/GRID_WIDTH,
       target->GetX()/GRID_WIDTH,target->GetY()/GRID_WIDTH);
   if(!n->RotateToMirDir8(dir,0))return;
  }
  CCharacter* victim=move.self?static_cast<CCharacter*>(n):static_cast<CCharacter*>(target);
  int mode=Mode(move.id);
  if(mode && mode!=1032 && (lancer?!armed:brain.primed!=move.id)){
   if(auto* prepare=Known(n,m.job,mode)){
    if(n->CastSpell(prepare,n,n->GetX(),n->GetY(),n->GetZ())==errSuccess){
     turn=(turn+t)%book.count;brain.primed=move.id;
     brain.next=now+GAME_FPS/2;return;
    }
   }
   if(lancer)continue; // Never fire a strike after its preparation failed.
  }
  brain.primed=0;
  auto result=n->CastSpell(skill,victim,victim->GetX(),victim->GetY(),victim->GetZ());
  if(result==errSuccess){
   turn=(turn+t+1)%book.count;
   if(type==99)brain.primaryHits=primary?brain.primaryHits+1:0;
   brain.next=now+GAME_FPS*5/4;
   if(move.rune && !(brain.runeSeen & (1u<<move.rune))){
    brain.runeSeen |= 1u<<move.rune;
    INF("[Wolong] boss=%d cast=%d rune=%d",4200+type,move.id,move.rune);
   }
   return;
  }
 }
 brain.next=now+GAME_FPS/2;
 if(distance>1 && (!moving||n->GetDestX()/GRID_WIDTH!=target->GetX()/GRID_WIDTH||n->GetDestY()/GRID_WIDTH!=target->GetY()/GRID_WIDTH))
  n->MoveTo(target->GetX(),target->GetY());
}
void Look(CNpc* n,CRole* viewer){
 if(!IsHuman(n)||!viewer||n->GetScene()!=viewer->GetScene())return;
 const auto& m=models[n->GetNpcData()->nTemplateID-4200];
 // Store the first roll in the actor's existing lifetime state. Tick
 // removes it with the spawn. Never reroll for another viewer or WS19.
 int wingId=m.wing, suit=10;
 if(!IsLord(n->GetNpcData()->nTemplateID)){
  auto& state=minds[n->GetObjID()];
  if(!state.wing){
   // Sets 8 and 11 have historically unsafe foot/head previews.
   constexpr int suits[]={1,2,3,4,5,6,7,9,10};
   state.suit=suits[g_Random(int(std::size(suits)))];
   state.wing=39501+g_Random(26);
  }
  wingId=state.wing;
  suit=state.suit;
 }
 // Couture table has consecutive body/head/feet triplets. WS420
 // orders them head/body/feet. Only publish visuals, never player buffs.
 const UINT32 body=UINT32(suit*3-2);
 const UINT32 data[]={n->GetObjID(),body+1,body,body+2};
 unsigned char look[18]={164,1};std::memcpy(look+2,data,sizeof(data));
 CCliMessageHandler::GetInstance().DoWsAppearance(viewer,420,reinterpret_cast<const char*>(look),sizeof(look),FALSE);
 const UINT32 wing[]={n->GetObjID(),UINT32(wingId)};
 CCliMessageHandler::GetInstance().DoWsAppearance(viewer,393,reinterpret_cast<const char*>(wing),sizeof(wing),FALSE);
}
}
