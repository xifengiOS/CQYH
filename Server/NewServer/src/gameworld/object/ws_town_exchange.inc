#ifndef _ROBOT
// Included in role.cpp. Only native WS117 / WS119 interactions in Tucheng.
namespace cqyh::town_exchange {
constexpr int BoWu=9672, Envoy=6311, Pages=202008, Charms=90226;
constexpr int Page=891200, Book=891210, Gift=891230;
constexpr const char8_t* Jobs[]={u8"战士",u8"法师",u8"刺客",u8"弓手",u8"道士",u8"龙枪",u8"妖师"};
constexpr const char8_t* Titles[]={
    u8"强化攻杀剑术",u8"强化野蛮冲撞",u8"强化诱惑之光",u8"强化瞬息移动",
    u8"强化精神力战法",u8"强化施毒术",u8"强化潜行术",u8"强化致残毒药",
    u8"强化二连射",u8"强化战术标记",u8"强化狂飙突刺",u8"强化钩镰枪法",
    u8"强化驭魂咒",u8"强化妖能化晶"
};
struct Offer {int id,price;const char8_t* title;};
constexpr Offer Gifts[]={{91185,20,u8"幸运币"},{111005,20,u8"苍月锦"},{1700029,50,u8"双倍经验丹50"}};
constexpr bool IsOption(int op){return op>=Page && op<Gift+3;}
const char* U(const char8_t* s){return reinterpret_cast<const char*>(s);}
bool Handles(CRole* r,CNpc* n){
    if(!n||!n->GetNpcData()||!r->GetScene()||r->GetScene()!=n->GetScene()||r->GetScene()->GetSceneTempID()!=147)return false;
    const auto id=n->GetNpcData()->nTemplateID;
    return id==BoWu||id==Envoy;
}
std::string Link(int op,const std::string& label){
    return "<#SO:"+std::to_string(op)+">"+label+"<#SO/>";
}
int Talk(CRole* r,CNpc* n,int op){
    if(!Handles(r,n)||n->GetObjID()!=r->GetInteractNpc()||r->CanInteract(n)!=errSuccess||
       r->GetState()!=rsPlaying||r->IsLoading()||r->IsDead()||r->GetTrade()->IsTrading()||
       r->GetMoveState()==CMS_STALL)return errNpcNotFound;
    const int npc=n->GetNpcData()->nTemplateID;
    const bool books=npc==BoWu;
    const int material=books?Pages:Charms;
    int job=r->GetClass();
    Offer reward{};
    if(op){
        if(!books && op>=Gift && op<Gift+3)reward=Gifts[op-Gift];
        else if(books && op>=Page && op<Page+7)job=op-Page;
        else if(books && op>=Book && op<Book+14){
            const int index=op-Book;
            const auto* skill=cqyh::strengthen::ByBook(38001+index);
            if(!skill)return errItemCannotUse;
            job=skill->job;
            reward={skill->book,400,Titles[index]};
        }else return errNpcNotFound;
    }
    if(books && (job<0||job>=7))return errItemCannotUse;
    auto* bag=r->GetItemBag();
    auto& h=CCliMessageHandler::GetInstance();
    auto show=[&](std::string message){
        std::string body="<#Dft>"+message+"<br>"+U(books?u8"随身武技书页 ":u8"随身灵符 ")+std::to_string(bag->GetItemCount(material));
        if(books){
            body+=std::string("<br>")+U(Jobs[job])+U(u8"强化技能书，每本 400 张武技书页。");
            for(const auto& skill:cqyh::strengthen::skills){
                const int i=skill.book-38001;
                if(skill.job==job && i>=0 && i<14)body+=Link(Book+i,U(Titles[i]));
            }
            body+=Link(Page+(job+6)%7,std::string(U(u8"上一职业 · "))+U(Jobs[(job+6)%7]));
            body+=Link(Page+(job+1)%7,std::string(U(u8"下一职业 · "))+U(Jobs[(job+1)%7]));
            if(job!=r->GetClass())body+=Link(Page+r->GetClass(),U(u8"返回本职业"));
        }else{
            for(int i=0;i<3;++i)
                body+=Link(Gift+i,std::string(U(Gifts[i].title))+U(u8" ×1　")+std::to_string(Gifts[i].price)+U(u8" 灵符"));
        }
        return h.DoOpenDialog(r,n->GetObjID(),body.c_str())?errSuccess:errNpcNotFound;
    };
    if(!reward.id)return show(U(books?u8"选择技能书兑换，右键使用学习。":u8"选择物品兑换，每次获得 1 个。"));
    if(bag->GetItemCount(material)<reward.price)return show(U(books?u8"武技书页不足。":u8"灵符不足。"));
    // Single game-thread operation. Award one via normal stacking/weight rules
    // first. The cost is a different stackable template in carried bags only.
    const int added=bag->AddItem(reward.id,1,ITEMLOG_SHOP,npc,FALSE);
    if(added!=errSuccess)return show(U(added==errItemBagTooHeavy?u8"背包负重不足，未扣材料。":u8"无法放入背包，请检查空位。未扣材料。"));
    if(bag->DeleteItemId(material,reward.price,ITEMLOG_SHOP,FALSE,npc)!=errSuccess){
        const int undo=bag->DeleteItemId(reward.id,1,ITEMLOG_SHOP,FALSE,npc);
        ERR("Town exchange debit failed role=%u npc=%d item=%d undo=%d",r->GetObjID(),npc,reward.id,undo);
        return show(U(u8"兑换异常，请联系管理员。"));
    }
    h.DoSaveRole(r,FALSE);
    return show(std::string(U(u8"兑换成功，获得"))+U(reward.title)+U(u8" ×1。"));
}
}
#endif
