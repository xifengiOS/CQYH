// Included by sorcerer_clone.cpp so both kinds of human proxy share the same
// entity allocator, independent spell book, movement, combat and cleanup.
namespace cqyh::sworn_assist {
namespace {
using Appearance = ExternalMessage::G2C_SYNC_ROLE_DATA;
struct Attack { int id{},level{},rune{}; };
struct Snapshot {
    CHero::PhantomStats fighter{};
    Appearance look{};
    int weapon{};
    std::array<Attack,3> attacks{};
};

// Only simple class attacks. Never replay summons, character inventory actions,
// transformations or brother commands. The final attack is the free basic hit.
std::array<int,3> AttackIds(int job) {
    switch(job) {
    case clsWarrior: return {1030};
    case clsMage: return {2531,2530};
    case clsRogue: return {1530};
    case clsArcher: return {2041,2059,2040};
    case clsTaoist: return {3005,3000};
    case clsSpear: return {1200};
    case clsSorcerer: return {3201,3200};
    default: return {};
    }
}

constexpr int AssistValue(int index,int value) {
    // Movement is measured in frames per step. Reducing it would speed up the actor.
    if(index==catWalkSpeed||index==catRunSpeed)return value;
    if(index==catExpRate||index==catMpToHpRemain)return 0;
    const int scaled=int(static_cast<INT64>(value)*7/10);
    return index==catMaxHp&&value>0&&!scaled?1:scaled;
}
static_assert(AssistValue(catMaxHp,100)==70 && AssistValue(catPhyDef,19)==13
    && AssistValue(catMagAtk,1000000000)==700000000 && AssistValue(catExpRate,100)==0);

// A versioned sequence of decimal fields (including UTF-8 name bytes). No
// packed structures or client pointers are serialized. Bind to role AND realm.
bool Decode(const std::string& data,unsigned memberId,int realm,Snapshot& out) {
    if(data.size()<3||data.size()>4096||data.compare(0,3,"S1,")!=0)return false;
    const char* p=data.data()+3;
    const char* end=data.data()+data.size();
    auto read=[&](auto& value) {
        auto parsed=std::from_chars(p,end,value);
        if(parsed.ec!=std::errc{}||parsed.ptr==end||*parsed.ptr!=',')return false;
        p=parsed.ptr+1;
        return true;
    };
    unsigned uid{},size{};
    int group{};
    auto& f=out.fighter;
    if(!read(uid)||uid!=memberId||!read(group)||realm!=group||!read(size)||!size||size>=sizeof(f.name))return false;
    for(unsigned i=0;i<size;++i) {
        unsigned byte{};
        if(!read(byte)||byte<32||byte>255)return false;
        f.name[i]=static_cast<char>(byte);
    }
    auto& d=out.look;
    if(!read(f.job)||f.job<clsPlayerBegin||f.job>=clsPlayerEnd||!read(f.sex)||(f.sex!=cstMale&&f.sex!=cstFemale)
        ||!read(f.level)||f.level<1||f.level>255||!read(out.weapon)||out.weapon<0||out.weapon>=WEAPONTYPE_TOTAL
        ||!read(d.byHairType)||!read(d.byHairColor)||!read(d.byFaceType)||!read(d.bySkinColor)||!read(d.byRefineFx))return false;
    for(auto& avatar:d.anAvatar)if(!read(avatar))return false;
    for(int i=catDefault+1;i<catTotal;++i) {
        int value{};
        if(!read(value))return false;
        f.attributes[i]=AssistValue(i,value);
    }
    if(f.attributes[catMaxHp]<=0||f.attributes[catMaxMp]<0)return false;
    const auto ids=AttackIds(f.job);
    for(unsigned i=0;i<ids.size()&&ids[i];++i) {
        auto& a=out.attacks[i];
        a.id=ids[i];
        if(!read(a.level)||a.level< -1||a.level>255||!read(a.rune)||a.rune<0||a.rune>255)return false;
    }
    return p==end;
}
}

std::string Capture(CRole* member) {
    if(!member||!member->GetObjID()||!member->GetItemBag()||member->GetAttr(catMaxHp)<=0)return {};
    const auto* name=member->GetName();
    if(!name||!*name||std::strlen(name)>=ROLE_NAME_LEN)return {};
    const auto ids=AttackIds(member->GetClass());
    if(!ids[0])return {};
    std::string data="S1,";
    auto add=[&](auto number){ data+=std::to_string(number);data+=','; };
    add(member->GetObjID());add(member->GetServerGroup());add(std::strlen(name));
    for(;*name;++name)add(static_cast<unsigned char>(*name));
    add(member->GetClass());add(member->GetSex());add(member->GetLevel());add(member->GetWeaponType());
    add(member->GetHairType());add(member->GetHairColor());add(member->GetFaceType());add(member->GetSkinColor());
    add(member->GetItemBag()->GetRefineFx());
    INT32 avatar[NES_VISIBLE_TOTAL]{};
    member->GetItemBag()->GetAppearance(avatar);
    for(auto item:avatar)add(item);
    for(int i=catDefault+1;i<catTotal;++i)add(member->GetAttr(i));
    for(auto id:ids)if(id) {
        auto spell=member->GetSpellBook().GetMainSpell(id);
        add(spell?spell->GetLevel():-1);add(spell?spell->GetRuneSlot():0);
    }
    Snapshot check{};
    return Decode(data,member->GetObjID(),member->GetServerGroup(),check)?data:std::string{};
}

bool Summon(CRole* owner,unsigned memberId,const std::string& snapshot,int seconds) {
    auto& world=CGameWorld::GetInstance();
    if(!owner||!memberId||memberId==owner->GetObjID()||seconds<=0||seconds>86400||world.FindRole(memberId)
        ||owner->GetState()!=rsPlaying||owner->IsLoading()||owner->IsDead()||owner->IsDeleteSelf()||!owner->GetScene()
        ||!StillMember(owner,memberId))return false;
    for(auto& entry:sorcerer_clone::states) {
        const auto& other=*entry.second;
        if(other.assistMember&&(other.ownerId==owner->GetObjID()||other.assistMember==memberId)
            &&sorcerer_clone::OwnerValid(other))return false;
    }

    Snapshot source{};
    if(!Decode(snapshot,memberId,owner->GetServerGroup(),source))return false;
    auto state=std::make_unique<sorcerer_clone::State>();
    auto& s=*state;
    s.owner=owner;s.ownerId=owner->GetObjID();s.assistMember=memberId;s.weaponType=source.weapon;
    for(unsigned i=0;i<source.attacks.size();++i) {
        auto a=source.attacks[i];
        if(!a.id)break;
        if(a.level<0) {
            if(i+1<source.attacks.size()&&source.attacks[i+1].id)continue;
            a.level=0; // Native rank-zero basic attack if not stored in the book.
        }
        auto spell=CSpellConfig::GetInstance().FindSpellTemplate(a.id,a.level,a.rune);
        if(!spell)continue;
        spell->CopyTo(&s.book.spells[a.id]);
        s.attacks.push_back(a.id);
    }
    if(s.attacks.empty())return false;
    UINT32 id{};
    auto actor=sorcerer_clone::Allocate(id);
    if(!actor)return false;
    if(!actor->InitPhantom(owner,id,&source.fighter)) {
        actor->UnInit();world.DelHero(actor);return false;
    }
    s.actor=actor;s.expires=world.GetGameFrame()+seconds*GAME_FPS;
    auto& d=s.appearance;
    d=source.look;d.wMsg=ExternalMessage::g2c_sync_role_data;d.dwRoleID=id;
    strxcpy(d.szName,source.fighter.name,sizeof(d.szName));
    d.byClass=actor->GetClass();d.bySex=actor->GetSex();
    d.byFaction=owner->GetFaction();d.dwPkValue=owner->GetPkValue();d.byPkMode=owner->GetPkMode();
    d.dwTeamID=owner->GetTeamID();d.dwGuildID=owner->GetGuildID();
    sorcerer_clone::states[id]=std::move(state);
    if(!sorcerer_clone::Place(s,owner->GetScene(),owner->GetX(),owner->GetY(),owner->GetZ())) {
        sorcerer_clone::EraseParked(id);
        return false;
    }
    INF("sworn assist owner=%u member=%u actor=%u job=%d seconds=%d hp=%d mp=%d spell=%d",
        owner->GetObjID(),memberId,id,actor->GetClass(),seconds,actor->GetAttr(catMaxHp),actor->GetAttr(catMaxMp),s.attacks.front());
    return true;
}

void Dismiss(CRole* owner,unsigned memberId) {
    if(!owner||!memberId)return;
    for(auto& entry:sorcerer_clone::states) {
        auto& s=*entry.second;
        if(s.owner==owner&&s.assistMember==memberId)s.actor->DeleteSelf();
    }
}
}
