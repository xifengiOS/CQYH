#ifndef _ROBOT
// Maps and IDs use the live server tables, not the client class ordering.
namespace cqyh::newcomer {
constexpr int RewardSlot=1997;
static_assert(RewardSlot<MAX_ROLE_VARIABLE_COUNT);
constexpr int Reached12=1<<12,Reached30=1<<13,Warned=1<<14;
constexpr int Pending12=(1<<10)-1,Pending30=1<<10;
constexpr int Pending=Pending12|Pending30;
constexpr int Gear(int job){
    // First class-specific war gear from shop 107. Six templates require 25,
    // the sorcerer's requires 30. Higher tiers are not beginner gear.
    switch(job){
    case clsWarrior:return 99999100;
    case clsMage:return 99999102;
    case clsTaoist:return 99999104;
    case clsRogue:return 99999106;
    case clsArcher:return 99999108;
    case clsSpear:return 99999110;
    case clsSorcerer:return 99999119;
    default:return 0;
    }
}
constexpr int Schedule(int state,int oldLevel,int level,int job){
    if(oldLevel<12 && level>=12 && !(state&Reached12)){
        state|=Reached12|31; // two stacks of medicine and three different stones
        if(job==clsTaoist)state|=Pending12&~31;
        if(job==clsArcher)state|=7<<5;
    }
    if(oldLevel<30 && level>=30 && !(state&Reached30))state|=Reached30|Pending30;
    return state;
}
void OnLevel(CRole* role,int oldLevel,int level){
    if(level<=oldLevel||role->IsLoading()||role->GetState()!=rsPlaying)return;
    const int before=role->GetVariable(RewardSlot);
    const int next=Schedule(before,oldLevel,level,role->GetClass());
    if(next!=before)role->SetVariable(RewardSlot,next);
}
void Notify(CRole* role,const char8_t* text){
    auto* message=reinterpret_cast<const char*>(text);
    CCliMessageHandler::GetInstance().DoChatMessage(role->GetSessionID(),"",0,role->GetObjID(),cltTvShow,
        message,static_cast<INT32>(std::strlen(message)+1));
}
void Deliver(CRole* role){
    const int before=role->GetVariable(RewardSlot);
    if(!(before&Pending)||role->GetState()!=rsPlaying||role->IsLoading()||!role->GetScene()||
       role->IsDead()||role->GetTrade()->IsTrading()||role->GetMoveState()==CMS_STALL)return;
    auto* bag=role->GetItemBag();
    const int job=role->GetClass();
    const int consumable=job==clsArcher?40202:40103;
    // DURTYPE_USE items each need their own GUID. One bit per successfully
    // inserted stack/instance keeps a full bag and relog from duplicating it.
    const int items[]={303,323,80203,80202,80201,consumable,consumable,consumable,40003,40013,Gear(job)};
    int state=before;
    for(int i=0;i<11;i++){
        const int bit=1<<i;
        if(!(state&bit))continue;
        if(role->GetLevel()<(i==10?30:12))continue;
        if(!items[i] || (i>=2 && !bag->GetFreeSlots(CONSLOT_DEFAULT)))break;
        if(bag->AddItem(items[i],i<2?50:1,ITEMLOG_QUEST_REWARD,i==10?30:12,TRUE)!=errSuccess)break;
        state&=~bit;
    }
    if(!(state&Pending))state&=~Warned;
    else state|=Warned;
    if(state==before)return;
    role->SetVariable(RewardSlot,state);
    auto& handler=CCliMessageHandler::GetInstance();
    handler.DoSaveRole(role,FALSE);
    if((before&Pending12)&&!(state&Pending12))Notify(role,u8"已领取12级补给，请查看背包。");
    if((before&Pending30)&&!(state&Pending30))Notify(role,u8"已领取30级职业战具，请查看背包。");
    if((state&Warned)&&!(before&Warned))Notify(role,u8"升级奖励尚未领完，请腾出背包空间，系统将自动补发。");
}

int Hunt(CRole* role,CNpc* npc){
    if(!npc||!npc->GetNpcData()||npc->GetNpcData()->nTemplateID!=6683||
       !role->GetScene()||npc->GetScene()!=role->GetScene()||role->GetScene()->GetSceneTempID()!=142||
       role->GetInteractNpc()!=npc->GetObjID()||role->CanInteract(npc)!=errSuccess||
       role->GetState()!=rsPlaying||role->IsLoading()||role->IsDead()||
       role->GetTrade()->IsTrading()||role->GetMoveState()==CMS_STALL)return errNpcNotFound;
    // Mir_Pb03.scn v12, auto-respawning mixed groups [801,802], coordinates in cm.
    static constexpr int spawns[][3]={
        {126912,67264,4425},{119616,75456,4994},{124736,71104,4715},{127296,69952,4710},
        {124096,74560,5005},{129728,65856,4668},{122176,76480,5012},{120256,78400,5005},
        {126784,73152,5003},{117952,79680,5007}
    };
    const int count=int(std::size(spawns)),first=g_Random(count);
    for(int i=0;i<count;++i){
        auto& pos=spawns[(first+i)%count];
        int point[1][3]{};
        if(!role->GetScene()->GetNearestAvailablePos(pos[0]*POINT_PER_CM+2*GRID_WIDTH,
            pos[1]*POINT_PER_CM,(pos[2]+128)*POINT_PER_CM,3,1,point))continue;
        if(CGameWorld::GetInstance().JumpTo(role,142,0,point[0][0],point[0][1],point[0][2],role->GetFaceDirection()))
            return errSuccess;
        break;
    }
    Notify(role,u8"暂时无法传送到练级区，请稍后再试。");
    return errSuccess;
}
}
#endif
