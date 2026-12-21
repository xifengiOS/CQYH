namespace cqyh::xiangmo {
namespace {
struct Route {const char8_t* name; int map,x,y,z,fee;};
// Verified landing cells in server cm, including ground elevation.
constexpr Route routes[]={
    {u8"死亡峡谷四层",202,98368,70976,26960,100000},
    {u8"石墓五层",162,124480,74048,7936,200000},
    {u8"祖玛寺庙五层",170,132416,29376,11552,300000},
    {u8"抉择之地",195,145728,30016,4672,500000},
    {u8"魔龙谷",242,131136,42432,8704,500000},
    {u8"牛魔寺庙六层",65,131520,43456,1456,500000},
    {u8"骨魔洞五层",55,131392,44864,8208,500000},
    {u8"石原荒漠",123,132160,41408,9776,300000}
};
constexpr int first=891101;
struct Trip { UINT32 session; int map,fee; };
std::map<UINT32,Trip> pending;
const char* Text(const char8_t* p){ return reinterpret_cast<const char*>(p); }
bool Handles(CRole* r,CNpc* npc){
    return npc && r->GetScene() && npc->GetScene()==r->GetScene() &&
        r->GetScene()->GetSceneTempID()==147 && npc->GetNpcData() && npc->GetNpcData()->nTemplateID==6098;
}
int Talk(CRole* r,CNpc* npc,int option){
    if(!Handles(r,npc)||r->CanInteract(npc)!=errSuccess||r->GetState()!=rsPlaying||
       r->IsLoading()||r->IsDead()||r->GetTrade()->IsTrading()||r->GetMoveState()==CMS_STALL)return errNpcNotFound;
    auto page=[&](const char8_t* title){
        std::string body=Text(title);
        for(int i=0;i<int(std::size(routes));++i){
            const auto& dest=routes[i];
            body+="<#SO:"+std::to_string(first+i)+">"+Text(dest.name)+"  "+
                std::to_string(dest.fee/10000)+Text(u8"万金币<#SO/>");
        }
        return CCliMessageHandler::GetInstance().DoOpenDialog(r,npc->GetObjID(),body.c_str())?errSuccess:errUnknownError;
    };
    if(!option)return page(u8"请选择目的地，到达后扣除金币。");
    if(option<first||option>=first+int(std::size(routes)))return errNpcNotFound;
    const auto& t=routes[option-first];
    if(r->GetItemBag()->GetMoney(MONEYTYPE_02)<t.fee)return page(u8"金币不足，无法传送。");
    auto* data=CSceneFileMgr::GetInstance().GetStaticData(t.map);
    INT32 x=t.x,y=t.y,z=t.z,point[1][3]{};
    if(!data || !data->GetNearestAvailablePos(x*POINT_PER_CM,y*POINT_PER_CM,(z+128)*POINT_PER_CM,12,1,point))
        return page(u8"目的地暂时无法到达。");
    auto id=r->GetObjID();
    pending[id]={r->GetSessionID(),t.map,t.fee};
    if(!CGameWorld::GetInstance().JumpTo(r,t.map,0,point[0][0],point[0][1],point[0][2],r->GetFaceDirection())){
        pending.erase(id);
        return page(u8"传送失败，未扣除金币。");
    }
    return errSuccess;
}
}
void Forget(CRole* r){pending.erase(r->GetObjID());}
void Enter(CRole* r,CScene* scene){
    auto trip=pending.extract(r->GetObjID());
    if(trip.empty())return;
    const auto& t=trip.mapped();
    if(t.session!=r->GetSessionID() || t.map!=scene->GetSceneTempID())return;
    const int result=r->GetItemBag()->SubMoney(MONEYTYPE_02,t.fee,MONEYLOG_TELEPORT_PLATFORM,6098);
    INF("[Xiangmo] role=%u map=%d fee=%d result=%d",r->GetObjID(),t.map,t.fee,result);
    LOG_CHECK_ERROR(result==errSuccess);
}
}
