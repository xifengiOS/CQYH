// Native SwornMain actions. Use only server state for ownership, costs and targets.
namespace cqyh::sworn_assist {
bool StillMember(CRole* owner,unsigned memberId){
 using namespace brother::ledger;
 auto head=Lead(owner);if(!head||memberId==owner->GetObjID())return false;
 auto& b=*Read(owner);auto it=b.find(memberId);
 return it!=b.end()&&it->second.leader==head;
}
}
namespace cqyh::brother {
namespace actions {
using namespace ledger;
auto& Cli(){return CCliMessageHandler::GetInstance();}
auto& World(){return CGameWorld::GetInstance();}
void Tell(CRole* r,const char8_t* t){if(r)r->Say(r->GetObjID(),cltTvShow,T(t));}
bool Ready(CRole* r){
 return r&&r->GetState()==rsPlaying&&r->GetScene()&&!r->IsDead()&&!r->IsLoading()&&
  !r->IsInJump()&&r->GetMoveState()!=CMS_STALL&&!r->GetTrade()->IsTrading();
}
bool Field(CRole* r){
 if(!Ready(r))return false;
 auto* d=r->GetScene()->GetSceneData();
 return d&&(d->nType==estStatic||d->nType==estLine)&&!d->bCannotBeRecalled&&!d->bCannotUseScroll;
}
void Reset(Entry& e){
 e.leader=0;e.society=0;e.societyName.clear();e.points=0;e.snapshot.clear();e.offline=0;
 e.transfer=0;e.until=Now()+86400;e.tasks.fill(0);
}
void Unlink(CRole* r){
 CloseOathJournal(r);
 const int previous=ActiveFlag(r);
 r->SetVariable(1885,0);r->SetVariable(1890,0);
 r->SetVariable(flags::Slot,flags::Activate(r->GetVariable(flags::Slot),0));
 guard::Cancel(r);SyncFlag(r,previous);Sync(r);Cli().DoSaveRole(r,FALSE);
 if(Modern(r))SendPanelSnapshot(r,true);
}
void InvitePlayer(CRole* r,CRole* other){
 const auto uid=r->GetObjID();
 if(!Ready(other)||r==other||other->GetScene()!=r->GetScene()||other->GetServerGroup()!=r->GetServerGroup()||
    !Modern(other)||Lead(r)!=uid||Lead(other)||Members(r)>=Capacity)
  return Tell(r,u8"请由大哥邀请同场景中尚未结义的玩家，确认名额充足且双方使用新版客户端。");
 auto& book=*Read(r);const auto id=other->GetObjID();
 if(book.contains(id)&&book.at(id).until>Now())return Tell(r,u8"对方离开兄弟会不足24小时。");
 std::erase_if(invitations,[](const auto& x){return x.second.until<Now();});
 if(invitations.contains(id))return Tell(r,u8"对方有待确认的邀请。");
 const auto& leader=book.at(uid);
 unsigned char buf[61]{};
 std::memcpy(buf,&uid,4);
 std::memcpy(buf+4,r->GetName(),(std::min)(size_t(31),std::strlen(r->GetName())));
 std::memcpy(buf+36,leader.societyName.data(),(std::min)(size_t(24),leader.societyName.size()));
 if(!Cli().DoWsAppearance(other,723,reinterpret_cast<const char*>(buf),sizeof(buf),FALSE))
  return Tell(r,u8"对方暂时收不到邀请。");
 invitations[id]={uid,Now()+120,leader.society,true};
 Tell(r,u8"已发出结义邀请，等待对方确认。");
}
void Join(CRole* r,Id inviter,bool accept){
 const auto uid=r->GetObjID();
 auto it=invitations.find(uid);
 if(it==invitations.end()||!it->second.fromPanel||it->second.head!=inviter)return Tell(r,u8"邀请已失效。");
 auto invite=it->second;invitations.erase(it);
 auto leader=World().FindValidRole(inviter);
 if(invite.until<Now()||!Ready(leader)||leader->GetServerGroup()!=r->GetServerGroup()||
    leader->GetScene()!=r->GetScene()||Lead(leader)!=inviter||Lead(r)||Members(leader)>=Capacity)
  return Tell(r,u8"邀请已失效，请与大哥在同一场景重新结义。");
 if(!accept)return Tell(leader,u8"对方已婉拒结义。");
 auto next=*Read(r);auto& self=next[uid];
 if(self.until>Now()){
  auto hint=Waiting(self.until);hint.resize(hint.find("<#SO:"));Cli().DoOpenDialog(r,0,hint.c_str());return;
 }
 if(next.at(inviter).society!=invite.society)return Tell(r,u8"邀请已失效。");
 self.Observe(r);self.leader=inviter;self.last=Now();self.offline=0;self.until=0;self.tasks.fill(0);
 if(!Save(r,next))return Tell(r,u8"保存失败，结义未生效。");
 Sync(r);Cli().DoSaveRole(r,FALSE);UpdateParty(r);
 Tell(leader,u8"新兄弟已加入。");Tell(r,u8"结义成功。");
}
struct Call{int key,until;Id session;std::uint64_t society;int map,line;bool paid;};
struct Offer{Id caller,session;int key;};
std::map<Id,Call> calls;
std::map<Id,Offer> offers;
constexpr int Begin=8800000,End=8899999;
int ticket=0;
bool Valid(CRole* r,int id){
 if(!flags::Valid(id)||ActiveFlag(r)!=id||!FlagCharges(r,id)||!flags::Eligible(r,id)){
  Tell(r,u8"请检查令旗激活状态、使用次数和兄弟会等级。");return false;
 }
 if(Read(r)->at(r->GetObjID()).ready[id-1]>Now()){
  Tell(r,u8"兄弟令尚未冷却。");return false;
 }
 return true;
}
bool Pay(CRole* r,int id){
 auto next=*Read(r);auto& e=next.at(r->GetObjID());
 const int seconds=FlagCooldown(r,id);
 if(seconds<=0||e.ready[id-1]>Now()||!FlagCharges(r,id))return false;
 e.ready[id-1]=Now()+seconds;
 if(!Save(r,next))return false;
 if(!SpendFlag(r,id)){Save(r,next);return false;}
 if(Modern(r)){
  Cli().DoAddCooldown(r,MakeCoolDownID(COOLDOWN_SPELL,flags::Rule(id,0).skill),seconds*GAME_FPS);
  SendPanelSnapshot(r,false);
 }
 return true;
}
void Request(CRole* r){
 if(!Field(r))return Tell(r,u8"当前位置不能召唤兄弟。");
 const auto uid=r->GetObjID(),head=Lead(r);auto& book=*Read(r);
 std::erase_if(calls,[](const auto& i){return i.second.until<Now();});
 std::erase_if(offers,[](const auto& i){auto c=calls.find(i.second.caller);return c==calls.end()||c->second.key!=i.second.key;});
 if(calls.contains(uid))return Tell(r,u8"召唤已发出，请等候兄弟答复。");
 ticket=(ticket+1)%49000;
 const int key=Begin+ticket*2;
 auto text=std::string(r->GetName())+T(u8" 召唤你前往身边，30秒内有效。<#SO:")+std::to_string(key)+
  T(u8">接受召唤<#SO/><#SO:")+std::to_string(key+1)+T(u8">留在原地<#SO/>");
 int sent=0;
 for(auto& [id,e]:book){
  if(e.leader!=head||id==uid||(head!=uid&&id!=head)||offers.contains(id))continue;
  auto other=World().FindValidRole(id);
  if(!Field(other)||!Same(r,other))continue;
  offers[id]={uid,other->GetSessionID(),key};++sent;
  Cli().DoOpenDialog(other,0,text.c_str());
 }
 if(!sent)return Tell(r,u8"当前没有可召唤的在线兄弟。普通成员只能召唤大哥。");
 calls[uid]={key,Now()+30,r->GetSessionID(),book.at(head).society,r->GetScene()->GetSceneTempID(),r->GetSceneID(),false};
 Tell(r,u8"召唤已发出，首位兄弟传送成功后扣除一次。");
}
void Answer(CRole* r,int option){
 auto it=offers.find(r->GetObjID());
 if(it==offers.end()||it->second.key!=(option&~1)||it->second.session!=r->GetSessionID())return;
 auto o=it->second;offers.erase(it);auto found=calls.find(o.caller);
 if(found==calls.end()||found->second.key!=o.key)return;
 auto& call=found->second;auto leader=World().FindValidRole(o.caller);
 if(!leader||leader->GetSessionID()!=call.session||!Same(leader,r)||call.until<Now())
  return Tell(r,u8"本次召唤已失效。");
 if(option&1)return Tell(leader,u8"一位兄弟选择留在原地。");
 auto head=Lead(r);
 if(!Field(leader)||!Field(r)||Read(r)->at(head).society!=call.society||
    (head!=o.caller&&head!=r->GetObjID())||leader->GetScene()->GetSceneTempID()!=call.map||
    leader->GetSceneID()!=call.line||(!call.paid&&!Valid(leader,1)))
  return Tell(r,u8"场景或令旗状态已变化，无法传送。");
 auto scene=leader->GetScene();auto d=scene->GetSceneData();
 if(r->GetLevel()<d->nMinPlayerLevel||(d->nMaxPlayerLevel>0&&r->GetLevel()>d->nMaxPlayerLevel)||
    r->GetLevel()<d->nMinPortalLevel||(d->nMaxPortalLevel>0&&r->GetLevel()>d->nMaxPortalLevel))
  return Tell(r,u8"等级不符合目的地要求。");
 auto data=CSceneFileMgr::GetInstance().GetStaticData(call.map);INT32 points[1][3]{};
 if(!data||!data->GetNearestAvailablePos(leader->GetX()+GRID_WIDTH,leader->GetY(),leader->GetZ()+GRID_WIDTH,6,1,points))
  return Tell(r,u8"兄弟身边暂无落脚点。");
 auto* pos=points[0];
 bool jumped=scene==r->GetScene()?r->JumpTo(pos[0],pos[1],pos[2],r->GetFaceDirection()):
  World().JumpTo(r,call.map,call.line,pos[0],pos[1],pos[2],r->GetFaceDirection());
 if(!jumped)return Tell(r,u8"当前无法传送。");
 if(!call.paid&&!Pay(leader,1)){calls.erase(o.caller);return Tell(leader,u8"召唤记录保存失败，请联系管理员。");}
 call.paid=true;Tell(leader,u8"兄弟已接受召唤。");
}
}
using namespace actions;
bool AnswerCall(CRole* r,int option){
 if(option<Begin||option>End)return false;
 if(r)Answer(r,option);return true;
}
void SyncFlag(CRole* r,int previous){
 if(!Modern(r))return;
 const int id=Lead(r)?ActiveFlag(r):0;
 if(previous&&previous!=id)Cli().DoRemoveSpell(r,flags::Rule(previous,0).skill);
 if(id&&FlagQuality(r,id)>=0){
  const int skill=flags::Rule(id,0).skill;
  Cli().DoLearnSpell(r,skill,FlagQuality(r,id)+1);
  const int left=Read(r)->at(r->GetObjID()).ready[id-1]-Now();
  if(left>0)Cli().DoAddCooldown(r,MakeCoolDownID(COOLDOWN_SPELL,skill),(std::min)(left,21600)*GAME_FPS);
 }
}
void UpdateParty(CRole* r,CRole* except){
 auto head=Lead(r);if(!head)return;
 for(const auto& [id,e]:*Read(r))if(e.leader==head){
  auto p=World().FindValidRole(id);
  if(p!=except&&Modern(p)&&r->GetServerGroup()==p->GetServerGroup())SendPanelSnapshot(p,true);
 }
}
void Exit(CRole* r){
 if(!r||!r->GetObjID())return;
 const Id uid=r->GetObjID();
 guard::Cancel(r);leaving.erase(uid);sessions.erase(uid);offers.erase(uid);calls.erase(uid);
 std::erase_if(invitations,[uid](auto& item){return item.first==uid||item.second.head==uid;});
 if(!Lead(r))return;
 auto next=*Read(r);auto& me=next.at(uid);
 me.Observe(r);me.last=me.offline=Now();me.powerAtExit=(std::max)(0,int(r->GetPow()));
 auto snapshot=sworn_assist::Capture(r);
 if(!snapshot.empty()&&snapshot.size()<=8192)me.snapshot=std::move(snapshot);
 if(!Save(r,next)){CRI("Sworn logout save failed id=%u",uid);return;}
 UpdateParty(r);
}
bool Chat(CRole* r,const char* text,int count){
 if(!Modern(r)||r->GetState()!=rsPlaying||!text||count<2||count>256||
    text[count-1]||std::memchr(text,0,count-1))return false;
 auto head=Lead(r);
 if(!head){Tell(r,u8"请先加入兄弟会。");return false;}
 const bool muted=World().GetGameTime()<=r->GetForbidChatTime();
 const auto& book=*Read(r);
 for(const auto& [id,e]:book){
  if(e.leader!=head||(muted&&id!=r->GetObjID()))continue;
  auto other=World().FindValidRole(id);
  if(!Modern(other)||other->GetServerGroup()!=r->GetServerGroup()||other->GetState()!=rsPlaying)continue;
  Cli().DoChatMessage(other->GetSessionID(),r->GetName(),r->GetObjID(),0xc0000000u,cltNormal,text,count);
 }
 return true;
}
bool Dissolve(CRole* r){
 const Id uid=r->GetObjID();if(Lead(r)!=uid)return false;
 auto next=*Read(r);const auto society=next.at(uid).society;
 std::vector<Id> members;
 for(auto& [id,e]:next)if(e.leader==uid){members.push_back(id);Reset(e);}
 if(!Save(r,next))return false;
 std::erase_if(invitations,[society](auto& i){return i.second.society==society;});
 for(Id id:members){
  leaving.erase(id);offers.erase(id);calls.erase(id);
  auto other=World().FindValidRole(id);
  if(!other||other->GetServerGroup()!=r->GetServerGroup())continue;
  Unlink(other);Tell(other,u8"兄弟会已解散，24小时内不能重新结义。");
 }
 return true;
}
void PanelAction(CRole* r,const unsigned char* p,unsigned size){
 if(!r||!p||size<2||!r->GetScene()||!r->GetObjID()||!Read(r))return;
 auto get=[p](int i,int n){unsigned v=0;std::memcpy(&v,p+i,n);return v;};
 const auto op=get(0,2),uid=r->GetObjID(),head=Lead(r);
 if(op==528&&size==2){
  const bool first=!Modern(r);
  sessions[uid]=r->GetSessionID();
  if(first&&head){SendPanelSnapshot(r,true);SyncFlag(r,0);UpdateParty(r,r);}
  else SendPanelSnapshot(r,true);
  if(!head&&Read(r)->contains(uid)&&Read(r)->at(uid).until>0)Unlink(r);
  return;
 }
 if(!Modern(r)||!Ready(r))return Tell(r,u8"请在正常游戏状态下操作。");
 if(op>=329&&op<=332){
  if(size!=(op==332?4u:14u)||!head)return;
  int id=get(2,2);if(!flags::Valid(id))return;
  int q=FlagQuality(r,id);
  if(op==331&&(q<0||q>=4))return Tell(r,u8"该令旗无法进阶。");
  int result=0;
  // The ten native slot indexes have no container IDs. Empty slots use 0xff.
  // Validate the full recipe against server-owned inventory like the quartermaster.
  RunFlag(r,nullptr,877100+id+10*(op==329?1:op==330?3:op==331?4+q:8),result,op==332?nullptr:p+4);
  return;
 }
 if(op==675&&size==6)return InvitePlayer(r,World().FindValidRole(get(2,4)));
 if(op==676&&size==7&&(p[2]==1||p[2]==2))return Join(r,get(3,4),p[2]==2);
 if(!head||op<670||op>673||size!=((op==670||op==673)?6u:2u))return;
 const Id target=size==6?get(2,4):uid;
 auto next=*Read(r);
 if(!next.contains(target)||next.at(target).leader!=head||(size==6&&target==uid))return;
 if(op==671?uid==head:uid!=head)return Tell(r,u8"无权执行此操作，大哥退出前须先让贤。");
 if(op==673){
  if(next.at(uid).transfer&&Now()-next.at(uid).transfer<86400)return Tell(r,u8"上次让贤不足24小时。");
  Transfer(next,uid,target,Now());
  if(!Save(r,next))return Tell(r,u8"保存失败。");
  UpdateParty(r);return Tell(r,u8"已完成让贤。");
 }
 if(op==672){if(!Dissolve(r))Tell(r,u8"解散未生效。");return;}
 Reset(next.at(target));
 if(!Save(r,next))return Tell(r,u8"保存失败。");
 auto who=World().FindValidRole(target);
 if(who&&who->GetServerGroup()==r->GetServerGroup()){
  Unlink(who);Tell(who,u8"已离开兄弟会。");
 }
 UpdateParty(r);
}
bool CastFlag(CRole* r,int spell,unsigned target){
 const int id=spell==19008?1:spell==19011?2:spell==19012?3:0;
 if(!id)return false;
 if(!Ready(r)||!Valid(r,id))return true;
 if(id==1){Request(r);return true;}
 if(id==2){
  if(!Field(r)){Tell(r,u8"此场景不能召唤助战分身。");return true;}
  auto head=Lead(r);auto& b=*Read(r);
  Id selected=0;
  for(const auto& [who,e]:b){
   if(e.leader!=head||who==r->GetObjID()||e.snapshot.empty()||World().FindRole(who))continue;
   if(who==target){selected=who;break;}
   if(!selected||e.powerAtExit>b.at(selected).powerAtExit)selected=who;
  }
  if(!selected){Tell(r,u8"暂无离线兄弟的战斗记录，请兄弟上线后正常退出一次。");return true;}
  if(!sworn_assist::Summon(r,selected,b.at(selected).snapshot,600)){
   Tell(r,u8"兄弟分身正在助战或暂时无法召唤。");return true;
  }
  if(!Pay(r,id)){
   sworn_assist::Dismiss(r,selected);Tell(r,u8"保存失败，已撤回分身。");return true;
  }
  Tell(r,u8"离线兄弟已助战，继承70%属性，持续10分钟，仅攻击怪物。");
 }else{
  auto other=World().FindValidRole(target);
  if(!Ready(other)||!Same(r,other)||!guard::Apply(r,other,FlagQuality(r,id))){
   Tell(r,u8"请选择附近可同心的兄弟。");return true;
  }
  if(!Pay(r,id)){guard::Cancel(r);Tell(r,u8"保存失败。");return true;}
  Tell(r,u8"同心已生效，10秒内你承受更多伤害。");Tell(other,u8"兄弟同心，10秒内受伤降低。");
 }
 return true;
}
}
