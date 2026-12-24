#include "ws_gem_recipe.h"
namespace cqyh::gems {
namespace menu {
const char* U(const char8_t* text){return reinterpret_cast<const char*>(text);}
constexpr int Root=878000, Page=878001, Pick=878100, Adjust=878200, Confirm=878300;
struct Choice {UINT32 session,npc;int recipe,luck,expires;};
std::map<UINT32,Choice> choices;
bool Here(CRole* r,CNpc* n){
    return r && n && n->GetNpcData() && n->GetNpcData()->nTemplateID==6194 &&
        r->GetScene() && r->GetScene()==n->GetScene();
}
std::string Link(int code,const std::string& text){
    return "<#SO:"+std::to_string(code)+">"+text+"<#SO/>";
}
std::string List(CRole* r,int page){
    std::string out=U(u8"印十月　灵石合成<br>同种一级灵石10个，金币500万，成功率10%。每张幸运符增加3%，失败消耗全部投入。");
    for(int i=page*8;i<(page+1)*8 && i<Count;++i){
        const auto& rec=Recipes[i];
        out+=Link(Pick+i,std::string(U(rec.name))+" ("+std::to_string(r->GetItemBag()->GetItemCount(rec.input))+")");
    }
    return out+Link(page?Root:Page,U(page?u8"上一页":u8"下一页"));
}
std::string Preview(CRole* r,const Choice& q){
    auto* bag=r->GetItemBag();const auto& rec=Recipes[q.recipe];
    std::string out=U(rec.name);
    out+=U(u8" ×10 → 同种2级灵石 ×1<br>金币500万，失败损失金币及全部投入材料。<br>幸运符 ");
    out+=std::to_string(q.luck)+"/"+std::to_string(bag->GetItemCount(LuckItem))+U(u8"　成功率 ")+std::to_string(Rate(q.luck)/100)+"%";
    if(q.luck>0)out+=Link(Adjust,U(u8"减少1张"))+Link(Adjust+1,U(u8"清空幸运符"));
    if(q.luck<MaxLuck)out+=Link(Adjust+2,U(u8"增加1张"))+Link(Adjust+3,U(u8"增加10张"))+Link(Adjust+4,U(u8"放入最多30张"));
    return out+Link(Confirm+q.recipe*31+q.luck,U(u8"确认合成一次"))+Link(Root,U(u8"返回"));
}
struct Material {
    int item,count,bound=0;
    bool Check(CItemBag* bag){
        UINT8 sizes[CONSLOT_COUNT]{};bag->GetContainerSizes(sizes);
        int remaining=count;
        for(int c:{CONSLOT_DEFAULT,CONSLOT_RESOURCE}){
            for(int i=0;remaining>0 && i<sizes[c];++i){
                auto* v=bag->GetItem(c,i);
                if(!v || v->m_iteminfo.m_nTemplateID!=item)continue;
                const int take=(std::min)(remaining,int(v->m_iteminfo.m_nCurDur));
                if(v->m_iteminfo.m_byBindType==BINDTYPE_BINDED)bound+=take;
                remaining-=take;
            }
        }
        return remaining==0;
    }
    void Restore(CItemBag* bag){
        for(int b=0;b<2;++b){
            int n=b?bound:count-bound;
            if(n && bag->AddItem(item,n,ITEMLOG_UPGRADE_SOUL,6194,b)!=errSuccess)
                CRI("Yin gem refund failed item=%d count=%d bound=%d",item,n,b);
        }
    }
};
}
const char* Dialog(CRole* r,CNpc* n,std::string& s){
    using namespace menu;
    if(!Here(r,n))return nullptr;
    choices.erase(r->GetObjID());
    if(r->GetLevel()<25)return U(u8"等级达到25级才可以进行灵石合成。");
    s=U(u8"我可以帮你把低级灵石合成高级灵石。<#SO:878000>灵石合成<#SO/>");
    return s.c_str();
}
bool Select(CRole* r,CNpc* n,int op,int& result){
    using namespace menu;
    if(op<Root||op>=879000)return false;
    result=errNpcNotFound;
    if(!Here(r,n))return true;
    result=r->CanInteract(n);
    if(result!=errSuccess)return true;
    auto& h=CCliMessageHandler::GetInstance();
    auto show=[&](const std::string& text){h.DoOpenDialog(r,n->GetObjID(),text.c_str());return true;};
    if(r->GetLevel()<25||r->IsDead()||r->GetMoveState()==CMS_STALL||r->GetTrade()->IsTrading())
        return show(U(u8"请达到25级，并结束交易、摆摊后再来。"));
    const auto uid=r->GetObjID();
    const int now=int(CGameWorld::GetInstance().GetGameTime());
    auto* bag=r->GetItemBag();
    if(op==Root||op==Page){choices.erase(uid);return show(List(r,op-Root));}
    if(op>=Pick && op<Pick+Count){
        if(choices.size()>1024)std::erase_if(choices,[now](const auto& x){return x.second.expires<now;});
        Choice q{r->GetSessionID(),n->GetObjID(),op-Pick,0,now+120};
        choices[uid]=q;
        return show(Preview(r,q));
    }
    const auto it=choices.find(uid);
    if(it==choices.end()||it->second.session!=r->GetSessionID()||it->second.npc!=n->GetObjID()||it->second.expires<now)
        return show(List(r,0));
    if(op>=Adjust&&op<=Adjust+4){
        int& luck=it->second.luck;
        const int request[]={luck-1,0,luck+1,luck+10,MaxLuck};
        const int limit=(std::min)(MaxLuck,int(bag->GetItemCount(LuckItem)));
        luck=std::clamp(request[op-Adjust],0,(std::max)(0,limit));
        return show(Preview(r,it->second));
    }
    const auto q=it->second;
    if(op!=Confirm+q.recipe*31+q.luck)return show(Preview(r,q));
    choices.erase(it); // consume the confirmation before any mutation
    const auto& rec=Recipes[q.recipe];
    auto finish=[&](const char8_t* msg){return show(std::string(U(msg))+Link(Pick+q.recipe,U(u8"再次选择"))+Link(Root,U(u8"返回")));};
    Material input{rec.input,Required},luck{LuckItem,q.luck};
    if(!input.Check(bag)||!luck.Check(bag))return finish(u8"灵石或幸运符不足，未扣费。");
    if(!bag->GetFreeSlots(CONSLOT_DEFAULT))return finish(u8"请预留一个背包空位。");
    if(bag->SubMoney(MONEYTYPE_02,Price,MONEYLOG_COMPOSE,6194)!=errSuccess)return finish(u8"金币不足，需500万金币。");
    const bool paid=bag->DeleteItemId(input.item,input.count,ITEMLOG_UPGRADE_SOUL,FALSE,6194)==errSuccess;
    const bool charms=paid && (!q.luck || bag->DeleteItemId(LuckItem,q.luck,ITEMLOG_UPGRADE_SOUL,FALSE,6194)==errSuccess);
    const bool win=charms && Win(q.luck,g_Random(10000));
    if(!charms || (win && bag->AddItem(rec.output,1,ITEMLOG_UPGRADE_SOUL,6194,input.bound||luck.bound)!=errSuccess)){
        if(charms)luck.Restore(bag);
        if(paid)input.Restore(bag);
        if(bag->AddMoney(MONEYTYPE_02,Price,MONEYLOG_COMPOSE,6194)!=errSuccess)
            CRI("Yin gem gold refund failed role=%u",uid);
        return finish(u8"合成未能执行，请检查背包。");
    }
    h.DoSaveRole(r,FALSE);
    return finish(win?u8"合成成功，同种2级灵石已放入背包。":u8"合成失败，灵石碎裂，本次投入已消耗。");
}
}
