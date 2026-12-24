#include <filesystem>
#include <iomanip>
#include <array>
#include <cstdint>
#include <cstring>
#include <set>
#include "ws_brother.h"
#include "ws_brother_power.h"
#include "quest_list.h"
#include "money_def.h"
#include "ws_brother_command.inc"
#include "sworn_assist.h"
#include "ws_sworn_guard.h"
namespace cqyh::brother {
namespace ledger {
using Id=UINT32;
struct Entry{
 Id leader=0;
 int points=0,last=0,until=0,transfer=0,week=0,earned=0;
 std::string name,snapshot;
 int offline=0,powerAtExit=0;
 std::array<int,3> ready{};
 // Only the current leader holds the society identity. A transfer preserves it.
 std::uint64_t society=0;
 std::string societyName;
 int level=0,job=0,sex=0;
 std::array<unsigned char,16> tasks{};
 void Observe(CRole* role){
  name=role->GetName();level=role->GetLevel();job=role->GetClass();sex=role->GetSex();
 }
};
using Book=std::map<Id,Entry>;
struct Realm{
 bool loaded=false;
 Book rows;
 // Rebuild only after successful load or save, never on the combat path.
 std::map<Id,int> totals;
 void Index(){
  totals.clear();
  for(const auto& [id,e]:rows)if(e.leader)totals[e.leader]+=e.points;
 }
};
std::map<int,Realm> realms;
std::string Path(int realm){return "reports/ws-brother-"+std::to_string(realm)+".txt";}
int Now(){return int(CGameWorld::GetInstance().GetGameTime());}
int Week(){return ((Now()+CGameWorld::GetInstance().GetTimeZone())/86400+3)/7;}
constexpr int WeeklyLimit=1000;
void Transfer(Book& b,Id current,Id successor,int now){
 auto& from=b.at(current);auto& to=b.at(successor);
 to.society=from.society;to.societyName=from.societyName;
 from.society=0;from.societyName.clear();
 for(auto& [id,e]:b)if(e.leader==current){e.leader=successor;e.transfer=now;}
}
Book* Read(CRole* r){
 if(!r)return nullptr;
 auto server=r->GetServerGroup();auto& state=realms[server];
 if(!state.loaded){
  auto path=Path(server);std::error_code ec;
  if(std::filesystem::exists(path,ec)){
   std::ifstream in(path);std::string tag;int count;
   if(!(in>>tag>>count)||(tag!="BR1"&&tag!="BR2"&&tag!="BR3")||count<0||count>100000)return nullptr;
   Book test;
   for(int i=0;i<count;++i){
    Id uid=0;Entry a;
    if(!(in>>uid>>a.leader>>a.points>>a.last>>a.until>>a.transfer>>a.week>>a.earned>>std::quoted(a.name))||
       !uid||a.points<0||a.points>10000000||a.earned<0||a.earned>WeeklyLimit)return nullptr;
    if(tag=="BR2"||tag=="BR3"){
     if(!(in>>a.society>>std::quoted(a.societyName)>>a.level>>a.job>>a.sex)||
        a.level<0||a.level>65535||a.job<0||a.job>6||a.sex<0||a.sex>2)return nullptr;
     for(auto& n:a.tasks){unsigned v;if(!(in>>v)||v>255)return nullptr;n=static_cast<unsigned char>(v);}
     if(tag=="BR3"){
      if(!(in>>a.offline>>a.powerAtExit>>a.ready[0]>>a.ready[1]>>a.ready[2]>>std::quoted(a.snapshot))||
         a.offline<0||a.powerAtExit<0||a.snapshot.size()>8192||a.snapshot.find_first_of("\r\n\t")!=std::string::npos||
         *std::min_element(a.ready.begin(),a.ready.end())<0)return nullptr;
     }
    }else if(a.leader==uid){
     // No historical creation time was recorded. Reserve the zero high word
     // for BR1 identities and defer the format upgrade until the next save.
     a.society=uid;a.societyName=a.name;
    }
    if(!test.emplace(uid,a).second)return nullptr;
   }
   in>>std::ws;if(!in.eof())return nullptr;
   std::map<Id,int> sizes;
   std::set<std::uint64_t> identities;
   for(auto& [id,e]:test){
    if(e.leader&&(!test.contains(e.leader)||test.at(e.leader).leader!=e.leader||++sizes[e.leader]>10))return nullptr;
    if(e.leader==id&&(!e.society||e.societyName.empty()||!identities.insert(e.society).second))return nullptr;
   }
   state.rows.swap(test);state.Index();
  }else if(ec)return nullptr;
  state.loaded=true;
 }
 return &state.rows;
}
bool Save(CRole* r,Book& next){
 auto path=Path(r->GetServerGroup()),tmp=path+".tmp";auto b=Read(r);if(!b)return false;
 std::error_code ec;std::filesystem::create_directories("reports",ec);if(ec)return false;
 std::ofstream out(tmp,std::ios::trunc);
 out<<"BR3 "<<next.size()<<"\n";
 for(auto& [id,e]:next){
  out<<id<<' '<<e.leader<<' '<<e.points<<' '<<e.last<<' '<<e.until<<' '<<e.transfer<<' '<<e.week<<' '<<e.earned<<' '<<std::quoted(e.name)
     <<' '<<e.society<<' '<<std::quoted(e.societyName)<<' '<<e.level<<' '<<e.job<<' '<<e.sex;
  for(auto n:e.tasks)out<<' '<<unsigned(n);
  out<<' '<<e.offline<<' '<<e.powerAtExit;for(int v:e.ready)out<<' '<<v;
  out<<' '<<std::quoted(e.snapshot)<<'\n';
 }
 out.close();
 if(!out||!MoveFileExA(tmp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return false;
 b->swap(next);realms[r->GetServerGroup()].Index();return true;
}
Id Lead(CRole* r){auto b=Read(r);return b&&b->contains(r->GetObjID())?b->at(r->GetObjID()).leader:0;}
void Sync(CRole* r){
 auto b=Read(r);if(!b||!b->contains(r->GetObjID()))return;
 int points=b->at(r->GetObjID()).points;
 if(r->GetVariable(1067)!=points){r->SetVariable(1067,points);CCliMessageHandler::GetInstance().DoUpdateRoleVariable(r,1067);}
}
const char* T(const char8_t* p){return reinterpret_cast<const char*>(p);}
bool Here(CRole* r,CNpc* n){return n&&r&&n->GetNpcData()&&n->GetNpcData()->nTemplateID==4811&&r->GetScene()&&n->GetScene()==r->GetScene()&&(r->GetScene()->GetSceneTempID()==143||r->GetScene()->GetSceneTempID()==147);}
constexpr int Capacity=5;
struct Invite{Id head;int until;std::uint64_t society;bool fromPanel;};
std::map<Id,UINT32> sessions;
bool Modern(CRole* r){
 if(!r||!r->GetScene()||!r->GetSessionID())return false;
 auto i=sessions.find(r->GetObjID());return i!=sessions.end()&&i->second==r->GetSessionID();
}

std::map<Id,Invite> invitations;
struct LeavePrompt{int until;std::uint64_t society;bool disband;UINT32 session;};
std::map<Id,LeavePrompt> leaving;
}
bool Same(CRole* a,CRole* b){return a&&b&&a!=b&&a->GetServerGroup()==b->GetServerGroup()&&ledger::Lead(a)&&ledger::Lead(a)==ledger::Lead(b);}
int Members(CRole* r){auto l=ledger::Lead(r);int sum=0;if(l)for(auto& [id,e]:*ledger::Read(r))sum+=e.leader==l;return sum;}
int Total(CRole* r){
 const auto head=ledger::Lead(r);if(!head)return 0;
 const auto& totals=ledger::realms.at(r->GetServerGroup()).totals;
 const auto it=totals.find(head);return it==totals.end()?0:it->second;
}

// The 907 bridge takes the body only. It adds the native header after checking
// the message shape. Never broadcast private membership, tasks or flag state.
void SendPanelSnapshot(CRole* r,bool includeMembership){
 using namespace ledger;
 if(!r||!r->GetScene()||!r->GetObjID())return;
 const auto* book=Read(r);if(!book)return;
 const Id uid=r->GetObjID(),head=Lead(r);
 auto send=[&](UINT16 op,const unsigned char* body,UINT32 bytes){
  return CCliMessageHandler::GetInstance().DoWsAppearance(r,op,reinterpret_cast<const char*>(body),bytes,FALSE);
 };
 auto put=[](unsigned char* dst,std::uint64_t value,int bytes=4){
  for(int i=0;i<bytes;++i)dst[i]=static_cast<unsigned char>(value>>(8*i));
 };
 auto text=[](unsigned char* dst,std::size_t size,const std::string& value){
  // GetName is UTF-8. A fixed width field needs a terminator and cannot end
  // in a partial codepoint. All packet storage starts zeroed.
  auto n=(std::min)(size-1,value.size());
  while(n&&n<value.size()&&(static_cast<unsigned char>(value[n])&0xc0)==0x80)--n;
  std::memcpy(dst,value.data(),n);
 };
 // A nonzero membership in 413 prompts a native detail request. 527 must
 // not repeat this trigger, but must clear stale membership after leaving.
 if(includeMembership||!head){
  unsigned char membership[16]{};
  put(membership,uid);
  if(head)put(membership+4,book->at(head).society,8);
  if(!send(413,membership,sizeof(membership)))return;
 }
 unsigned char commands[24]{};
 for(int id=1;id<=3;++id){
  auto* row=commands+(id-1)*8;
  put(row,id,2);
  const int q=head?FlagQuality(r,id):-1;
  if(q>=0){
   put(row+2,q,2);
   put(row+4,ActiveFlag(r)==id?2:1,2);
   put(row+6,FlagCharges(r,id),2);
  }
 }
 if(!head){
  send(416,commands,sizeof(commands));
  return;
 }
 const auto& leader=book->at(head);
 const auto& self=book->at(uid);
 constexpr int header=33,stride=48,maxMembers=10;
 unsigned char info[header+stride*maxMembers]{};
 static_assert(sizeof(info)==513);
 text(info,25,leader.societyName);
 int count=0;
 auto append=[&](Id id,const Entry& e){
  auto* member=info+header+stride*count;
  auto* online=id==uid?r:CGameWorld::GetInstance().FindValidRole(id);
  if(online&&(online->GetServerGroup()!=r->GetServerGroup()||(id!=uid&&e.offline&&!Modern(online))))online=nullptr;
  put(member,id);
  if(!online)put(member+4,e.offline);
  put(member+8,++count,2);
  put(member+10,(std::min)(e.points,65535),2);
  member[12]=static_cast<unsigned char>(online?online->GetClass():e.job);
  member[13]=static_cast<unsigned char>(std::clamp(int(online?online->GetLevel():e.level),0,255));
  member[14]=online?1:0;
  member[15]=static_cast<unsigned char>(online?online->GetSex():e.sex);
  if(online)text(member+16,32,online->GetName());
  else text(member+16,32,e.name);
 };
 append(head,leader);
 for(const auto& [id,e]:*book)if(e.leader==head&&id!=head){
  if(count>=maxMembers)return;
  append(id,e);
 }
 // +25 is the forced-rename flag. No rename was requested.
 put(info+29,count);
 if(!send(721,info,header+stride*count))return;

 const bool current=self.week==Week();
 unsigned char tasks[26]{},personal[4]{},weekly[8]{};
 put(tasks,std::clamp(int(r->GetVariable(1885)),0,999),2);
 put(tasks+2,std::clamp(int(r->GetVariable(1890)),0,4),2);
 if(current)std::copy(self.tasks.begin(),self.tasks.end(),tasks+10);
 put(personal,self.points);
 put(weekly,current?self.earned:0);put(weekly+4,WeeklyLimit);
 if(!send(414,tasks,sizeof(tasks))||!send(415,personal,sizeof(personal))||
    !send(416,commands,sizeof(commands)))return;
 send(725,weekly,sizeof(weekly));
}
bool CreditWine(CRole* a,CRole* b){
 if(!Same(a,b))return false;
 auto next=*ledger::Read(a);
 for(auto r:{a,b}){auto& e=next[r->GetObjID()];if(e.points>9999900)return false;e.points+=100;}
 if(!ledger::Save(a,next))return false;
 ledger::Sync(a);ledger::Sync(b);UpdateParty(a);return true;
}
// Cancel only open milestone quests. The completed bits and reward history
// are permanent, independent of the current society.
bool CloseOathJournal(CRole* r){
 auto& quests=r->GetQuestList();auto& cli=CCliMessageHandler::GetInstance();
 bool changed=false;
 for(int id=2035;id<=2037;++id){
  if(!quests.GetAcceptedQuest(id))continue;
  if(quests.CanAbandon(id)!=errSuccess||quests.Abandon(id)!=errSuccess){
   CRI("Cannot close brother quest %d for role %u",id,r->GetObjID());continue;
  }
  cli.DoAbandonQuest(r,id);cli.DoDLAbandonQuest(r,id);changed=true;
 }
 return changed;
}
std::string Waiting(int until){
 using namespace ledger;
 int left=(std::max)(0,until-Now());
 char text[208]{};
 snprintf(text,sizeof(text),T(u8"离会后24小时内不能创建或加入兄弟会。<br>剩余 %d小时%02d分%02d秒<#SO:877000>刷新剩余时间<#SO/>"),
   left/3600,(left/60)%60,left%60);
 return text;
}
namespace actions {void Unlink(CRole*);void Reset(ledger::Entry&);}
void Enter(CRole* r){
 using namespace ledger;
 if(!Read(r))return;
 auto head=Lead(r);if(!head){
  Sync(r);
  if(CloseOathJournal(r))CCliMessageHandler::GetInstance().DoSaveRole(r,FALSE);
  return;
 }
 auto next=*Read(r);auto now=Now();auto uid=r->GetObjID();
 auto& self=next[uid];
 if(self.offline||now-self.last>300||self.level!=r->GetLevel()||self.job!=r->GetClass()||self.sex!=r->GetSex()||self.name!=r->GetName()){
  self.last=now;self.offline=0;self.Observe(r);
  if(head!=uid&&now-next[head].last>=604800&&!CGameWorld::GetInstance().FindValidRole(head)){
   Id successor=uid;
   for(auto& [id,e]:next)if(e.leader==head&&id!=head&&id<successor)successor=id;
   Transfer(next,head,successor,now);
  }
  Save(r,next);
 }
 Sync(r);
}
void Award(CRole* r,int amount){Award(r,amount,0);}
void Award(CRole* r,int amount,int task){
 using namespace ledger;
 if(!Lead(r)||task<0||task>11||task==3)return;
 auto next=*Read(r);auto& e=next[r->GetObjID()];int week=Week();
 if(week!=e.week){e.earned=0;e.week=week;e.tasks.fill(0);}
 amount=(std::min)({amount,WeeklyLimit-e.earned,10000000-e.points});if(amount<=0)return;
 if(task&&e.tasks[task]<255)++e.tasks[task];
 e.points+=amount;e.earned+=amount;if(Save(r,next)){Sync(r);UpdateParty(r);}
}
bool Together(CRole* r){
 if(!r||!r->GetSessionID()||!r->GetScene()||!r->GetTeamID()||!ledger::Lead(r))return false;
 auto& world=CGameWorld::GetInstance();auto team=world.FindTeam(r->GetTeamID());
 if(!team)return false;
 bool self=false,partner=false;
 for(int i=0;i<team->GetMaxMemberCount();++i){
  auto id=team->GetMemberTable(i).dwRoleID;if(!id)continue;
  if(id==r->GetObjID()){self=true;continue;}
  auto other=world.FindValidRole(id);
  if(other&&other->GetSessionID()&&other->GetTeamID()==r->GetTeamID()&&other->GetScene()==r->GetScene()&&Same(r,other))partner=true;
 }
 return self&&partner;
}
void TeamAward(CRole* r,int task){
 if(task>=4&&task<=11&&Together(r))Award(r,50,task);
}
void OnEntry(CRole* r,CScene* scene){
 if(!r||!scene||scene->GetSceneTempID()!=72||!Together(r))return;
 // Shared entry can deliver separate callbacks. Credit each present brother once per instance.
 auto& world=CGameWorld::GetInstance();auto team=world.FindTeam(r->GetTeamID());
 if(!team)return;
 for(int i=0;i<team->GetMaxMemberCount();++i){
  auto id=team->GetMemberTable(i).dwRoleID;if(!id)continue;
  auto m=world.FindValidRole(id);
  if(!m||m->GetScene()!=scene||m->GetTeamID()!=r->GetTeamID()||(m!=r&&!Same(r,m)))continue;
  int day=(ledger::Now()+world.GetTimeZone())/86400;
  int stamp=day*128+int(m->GetDungeonEnterCount(72));
  if(!m->GetDungeonEnterCount(72)||m->GetVariable(1889)==stamp)continue;
  m->SetVariable(1889,stamp);TeamAward(m,4);CCliMessageHandler::GetInstance().DoSaveRole(m,FALSE);
 }
}
void Kill(CRole* r,CNpc* n){
 if(!r||!n||n->IsPet()||n->IsSummoned()||n->GetHostID()||!n->IsDead()||!ledger::Lead(r))return;
 if(n->GetScene()&&n->GetScene()==r->GetScene()&&n->GetScene()->GetSceneTempID()==229&&n->GetNpcData()&&n->GetQuality()==nqElite){
  int elites=r->GetVariable(1890)+1;r->SetVariable(1890,elites%5);
  if(elites>=5)Award(r,10,2);
 }
 int count=r->GetVariable(1885)+1;
 r->SetVariable(1885,count%1000);if(count>=1000)Award(r,10,1);
}

// Personal milestones use the real quest journal. Guild-wide rewards use
// the separate claim mask below and must never replace these quests.
namespace journal {
constexpr int First=2035,Last=2037;
constexpr int Required(int id){return id==2035?500:id==2036?3000:6000;}
int Next(CRole* role){
 auto& q=role->GetQuestList();
 for(int id=First;id<=Last;++id)
  if(!q.IsQuestCompleted(id))return id;
 return 0;
}
std::string View(CRole* r) {
 using namespace ledger;
 const int id=Next(r),points=Read(r)->at(r->GetObjID()).points;
 std::string page;
 if(id){
  const int stage=id-First,goal=Required(id);
  const bool accepted=r->GetQuestList().GetAcceptedQuest(id)!=nullptr;
  const bool ready=points>=goal;
  constexpr const char8_t* titles[]={u8"兄弟之谊（一）",u8"兄弟之谊（二）",u8"兄弟之谊（三）"};
  constexpr const char8_t* rewards[]={u8"兄弟协助令图纸",u8"兄弟召唤令图纸",u8"兄弟同心令图纸"};
  page=T(titles[stage]);
  page+=T(!accepted?u8"　可接取":ready?u8"　可交付":u8"　进行中");
  page+=T(u8"<br>个人情谊 ")+std::to_string(points)+" / "+std::to_string(goal);
  if(!ready)page+=T(u8"　还差 ")+std::to_string(goal-points)+T(u8" 点");
  page+=T(u8"<br>奖励　");page+=T(rewards[stage]);page+=T(u8" × 1");
  if(!accepted||ready){
   page+="<#SO:"+std::to_string((accepted?877053:877050)+stage)+">";
   page+=T(accepted?u8"交付任务，领取图纸<#SO/>":u8"接取兄弟之谊<#SO/>");
  }
 }else{
  page=T(u8"兄弟之谊　全部完成<br>三阶段图纸均已领取。<br>个人情谊 ")+std::to_string(points);
 }
 page+=T(u8"<#SO:877056>情谊进度与获取方法<#SO/><#SO:877006>查看成员情谊<#SO/><#SO:877000>返回结义官<#SO/>");
 return page;
}
std::string Progress(CRole* r){
 using namespace ledger;
 const auto& e=Read(r)->at(r->GetObjID());
 std::string page=T(u8"本周任务情谊 ")+std::to_string(e.week==Week()?e.earned:0)+" / "+std::to_string(WeeklyLimit);
 const int sum=Total(r),tier=power::ForPoints(sum).level;
 page+=T(u8"<br>全会情谊 ")+std::to_string(sum);
 if(tier<7)page+=T(u8"　升级还差 ")+std::to_string(power::tiers[tier].threshold-sum);
 else page+=T(u8"　已满级");
 page+=T(u8"<br>击杀怪物 ")+std::to_string(r->GetVariable(1885))+"/1000"+T(u8"　冥海精英 ")+std::to_string(r->GetVariable(1890))+"/5";
 page+=T(u8"<br>组队做任务或共饮情谊酒。同队同图时享受等级增益。");
 page+=T(u8"<#SO:877049>返回兄弟之谊<#SO/><#SO:877000>返回结义官<#SO/>");
 return page;
}
}
bool Dissolve(CRole*);
const char* Dialog(CRole* r,CNpc* n,std::string& s){
 using namespace ledger;if(!Here(r,n))return nullptr;
 auto b=Read(r);if(!b)return T(u8"兄弟会记录暂不可用，请稍后再试。");
 auto me=r->GetObjID(),head=Lead(r);
 if(!head){
  if(b->contains(me)&&b->at(me).until>Now()){
   s=Waiting(b->at(me).until);return s.c_str();
  }
  s=T(u8"阁下似乎仍在孤身奋勇，是否有意自建或加入兄弟会？<#SO:877001>使用金兰谱创建兄弟会<#SO/><#SO:877002>寻找兄弟会<#SO/>");
  if(auto i=invitations.find(me);i!=invitations.end()&&i->second.until>=Now()&&b->contains(i->second.head)){
   s+=T(u8"<br>邀请人：");s+=b->at(i->second.head).name;s+=T(u8"<#SO:877004>同意结义<#SO/><#SO:877005>拒绝邀请<#SO/>");
  }
 }else{
  s=T(u8"大哥　");s+=b->at(head).name;
  const int tier=power::ForPoints(Total(r)).level;
  s+=T(u8"<br>")+std::to_string(tier)+T(u8"级　")+T(power::names[tier])+T(u8"　成员 ")+std::to_string(Members(r))+"/"+std::to_string(Capacity);
  s+=T(u8"<br>全会情谊 ")+std::to_string(Total(r));
  s+=T(u8"　个人 ")+std::to_string(b->at(me).points);
  s+=T(u8"<#SO:877049>兄弟之谊任务<#SO/><#SO:877006>成员与管理<#SO/><#SO:877007>全会情谊奖励<#SO/><#SO:877100>兄弟令制作、修复与进阶<#SO/>");
  return s.c_str();
 }
 s+=T(u8"<#PC:rlActivity23><#UI:OpenRankListEx>查看本轮排行<#UI/><#INS:S108>关于兄弟会<#INS/>");return s.c_str();
}
bool Select(CRole* r,CNpc* n,int option,int& result){
 using namespace ledger;
 if(option<877000||option>=877200)return false;
 result=errNpcNotFound;if(!Here(r,n))return true;
 result=r->CanInteract(n);if(result!=errSuccess)return true;
 if(r->IsDead()||r->GetMoveState()==CMS_STALL||r->GetTrade()->IsTrading()){result=errItemCannotUse;return true;}
 if(option>=877100)return Command(r,n,option,result);
 auto& h=CCliMessageHandler::GetInstance();
 auto show=[&](const std::string& s){h.DoOpenDialog(r,n->GetObjID(),s.c_str());return true;};
 auto say=[&](const char8_t* msg){return show(T(msg));};
 auto b=Read(r);if(!b)return say(u8"兄弟会记录暂不可用。");
 auto uid=r->GetObjID(),head=Lead(r);int now=Now(),op=option-877000;
 auto& world=CGameWorld::GetInstance();auto team=world.FindTeam(r->GetTeamID());
 auto next=*b;auto& me=next[uid];me.Observe(r);
 auto save=[&](){
  if(!Save(r,next))return say(u8"保存失败，操作未生效。");
  Sync(r);h.DoSaveRole(r,FALSE);UpdateParty(r);std::string text;Dialog(r,n,text);return show(text);
 };
 if(!op){leaving.erase(uid);std::string text;Dialog(r,n,text);return show(text);}
 if(!head){
  if(op==5){invitations.erase(uid);return say(u8"已拒绝邀请。");}
  if(op==2){
   std::string a=T(u8"请大哥右键邀请，或一起组队到结义官处结义。");
   int shown=0;
   for(auto& [id,e]:*b)if(id==e.leader&&shown<2){
    auto owner=world.FindValidRole(id);
    if(owner&&owner->GetServerGroup()==r->GetServerGroup()&&Members(owner)<Capacity){a+="<br>"+e.name;++shown;}
   }
   a+=T(u8"<#SO:877000>返回<#SO/>");
   return show(a);
  }
  if(me.until>now)return show(Waiting(me.until));
  if(op==1)return say(u8"创建将消耗一本金兰谱，并由你担任大哥。<#SO:877011>确认创建<#SO/><#SO:877000>取消<#SO/>");
  if(op==11){
   auto* bag=r->GetItemBag();
   if(bag->GetItemCount(80013,FALSE)<1||bag->DeleteItemId(80013,1,ITEMLOG_EXCHANGE,FALSE,4811)!=errSuccess)return say(u8"请先到主城杂货店购买金兰谱。");
   me.leader=uid;me.last=now;me.until=0;me.tasks.fill(0);
   me.society=(std::uint64_t(UINT32(now))<<32)|uid;me.societyName=me.name;
   if(!Save(r,next)){bag->AddItem(80013,1,ITEMLOG_EXCHANGE,4811,FALSE);return say(u8"创建失败，金兰谱已退回。");}
   invitations.erase(uid);Sync(r);h.DoSaveRole(r,FALSE);return say(u8"兄弟会创建成功，右键玩家头像邀请结义，或组队后在这里招募。<#SO:877049>兄弟面板与任务<#SO/><#SO:877000>返回<#SO/>");
  }
  if(op==4){
   auto p=invitations.extract(uid);if(!p||p.mapped().until<now)return say(u8"邀请已失效。");
   auto leader=world.FindValidRole(p.mapped().head);
   if(!leader||!team||leader->GetTeamID()!=r->GetTeamID()||leader->GetScene()!=r->GetScene()||Lead(leader)!=p.mapped().head||Members(leader)>=Capacity||leader->GetServerGroup()!=r->GetServerGroup()||b->at(p.mapped().head).society!=p.mapped().society)return say(u8"请确认大哥仍在同队同场景且兄弟会未满。");
   me.leader=p.mapped().head;me.last=now;me.until=0;me.tasks.fill(0);return save();
  }
  return say(u8"请先创建或加入兄弟会。");
 }
 if(op==49)return show(journal::View(r));
 if(op>=50&&op<=55){
  const int id=journal::First+(op-50)%3;
  if(id!=journal::Next(r))return show(journal::View(r));
  Sync(r);
  auto& q=r->GetQuestList();const bool deliver=op>=53;
  if(deliver!=bool(q.GetAcceptedQuest(id)))return show(journal::View(r));
  if(deliver){
   if(me.points<journal::Required(id))return show(journal::View(r));
   result=q.CanComplete(id);
   if(result==errSuccess)result=q.Complete(id,0);
   if(result==errSuccess)h.DoDLCompleteQuest(r,id);
  }else{
   result=q.CanAccept(id,qatNpc,static_cast<INT32>(n->GetObjID()));
   if(result==errSuccess)result=q.Accept(id);
  }
  if(result!=errSuccess)return true;
  h.DoUpdateRoleVariable(r,1067);
  h.DoSaveRole(r,FALSE);
  return show(journal::View(r));
 }
 if(op==56)return show(journal::Progress(r));
 if(op==6||(op>=61&&op<=64)){
  // Two members per page, including the final page of a ten-person society.
  const int pages=(Members(r)+1)/2;
  const int page=op==6||op-60>=pages?0:op-60;
  std::string a=T(u8"成员情谊　")+std::to_string(page+1)+"/"+std::to_string(pages);
  int index=0;
  for(const auto& [id,e]:*b)if(e.leader==head&&index++/2==page)
   a+="<br>"+e.name+T(u8"　")+std::to_string(e.points);
  if(pages>1)a+=page+1<pages?"<#SO:"+std::to_string(877061+page)+T(u8">下一页<#SO/>"):T(u8"<#SO:877006>回到首页<#SO/>");
  a+=T(u8"<#SO:877057>兄弟会管理<#SO/><#SO:877058>排行与说明<#SO/><#SO:877000>返回结义官<#SO/>");
  return show(a);
 }
 if(op==57){
  if(uid==head)return say(u8"兄弟会管理　大哥<#SO:877003>邀请同队成员结义<#SO/><#SO:877008>兄弟让贤<#SO/><#SO:877009>解散兄弟会<#SO/><#SO:877006>返回成员列表<#SO/>");
  return say(u8"兄弟会管理　成员<#SO:877010>退出兄弟会<#SO/><#SO:877006>返回成员列表<#SO/>");
 }
 if(op==58)return say(u8"兄弟会排行与说明<#PC:rlActivity23><#UI:OpenRankListEx>查看本轮排行<#UI/><#INS:S108>关于兄弟会<#INS/><#SO:877006>返回成员列表<#SO/>");
 if(op==3&&head==uid){
  if(!team||Members(r)>=Capacity)return say(u8"请先组队并确认兄弟会未满。");
  int sent=0;std::erase_if(invitations,[now](const auto& p){return p.second.until<now;});
  for(int i=0;i<team->GetMaxMemberCount();i++){
   Id id=team->GetMemberTable(i).dwRoleID;if(!id||uid==id)continue;
   auto m=world.FindValidRole(id);if(!m||m->GetScene()!=r->GetScene()||Lead(m)||m->GetTeamID()!=r->GetTeamID())continue;
   invitations[id]={uid,now+120,me.society,false};++sent;
   m->Say(id,cltTvShow,T(u8"队友邀请你结拜，请在两分钟内与兄弟结义官对话确认。"));
  }
  return sent?say(u8"已发出邀请，请队友在结义官处确认。"):say(u8"同一场景内没有可邀请的队友。");
 }
 if(op==7)return say(u8"情谊奖励每种仅可领取一次。<#SO:877021>志同道合：兄弟协助令图纸<#SO/><#SO:877022>肝胆相照：兄弟召唤令图纸<#SO/><#SO:877023>情同手足：兄弟同心令图纸<#SO/>");
 if(op>=21&&op<=23){
  constexpr int threshold[]={4000,30000,50000},items[]={22002,22001,22003};int i=op-21;
  if(Total(r)<threshold[i])return show(T(u8"兄弟会总情谊需达到 ")+std::to_string(threshold[i]));
  int mask=r->GetVariable(1886);
  if(mask&(1<<i))return say(u8"已领取过这份奖励。");
  result=r->GetItemBag()->AddItem(items[i],1,ITEMLOG_QUEST_REWARD,4811,TRUE);
  if(result==errSuccess){r->SetVariable(1886,mask|(1<<i));h.DoSaveRole(r,FALSE);return say(u8"图纸已放入背包。");}
  return true;
 }
 if((op==8||(op>=71&&op<=74))&&uid==head){
  const int pages=Members(r)/2;
  if(!pages)return say(u8"尚无其他兄弟。<#SO:877057>返回管理<#SO/>");
  const int page=op==8||op-70>=pages?0:op-70;
  std::string a=T(u8"请选择接任大哥的兄弟　")+std::to_string(page+1)+"/"+std::to_string(pages);
  int j=0;
  for(const auto& [id,e]:next)if(e.leader==head&&id!=head){
   if(j/2==page)a+="<#SO:"+std::to_string(877030+j)+">"+e.name+"<#SO/>";
   ++j;
  }
  if(pages>1)a+=page+1<pages?"<#SO:"+std::to_string(877071+page)+T(u8">下一页<#SO/>"):T(u8"<#SO:877008>回到首页<#SO/>");
  return show(a+T(u8"<#SO:877057>返回管理<#SO/>"));
 }
 if(op>=30&&op<40&&uid==head){
  if(me.transfer&&now-me.transfer<86400)return say(u8"上次让贤不足24小时。");
  int j=0;Id to=0;for(auto& [id,e]:next)if(e.leader==head&&id!=head&&j++==op-30)to=id;
  if(!to)return say(u8"请重新选择。");
  Transfer(next,uid,to,now);
  return save();
 }
 if((op==9&&head==uid)||(op==10&&head!=uid)){
  leaving[uid]={now+45,b->at(head).society,head==uid,r->GetSessionID()};
  return say(head==uid?
   u8"解散将清空全员情谊，所有成员24小时内不能再加入。<#SO:877012>确认解散兄弟会<#SO/><#SO:877000>取消<#SO/>":
   u8"离开将清空个人情谊，24小时内不能再加入。<#SO:877012>确认退出<#SO/><#SO:877000>取消<#SO/>");
 }
 if(op==12){
  auto prompt=leaving.extract(uid);
  if(prompt.empty()||prompt.mapped().session!=r->GetSessionID()||prompt.mapped().until<now||
     prompt.mapped().society!=b->at(head).society||prompt.mapped().disband!=(uid==head))
   return say(u8"请重新确认。");
  if(head==uid)return say(Dissolve(r)?u8"兄弟会已解散。":u8"保存失败，未解散。");
  actions::Reset(me);
  if(!Save(r,next))return say(u8"保存失败。");
  actions::Unlink(r);return show(Waiting(b->at(uid).until));
 }
 return say(u8"请重新打开结义官对话。");
}
}
