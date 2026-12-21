#pragma once
namespace cqyh { namespace bicheng {
enum MainAttribute { Physical, Magic, Tao, Stab, Archery };
// Native class order: Warrior, Mage, Rogue, Archer, Taoist, Spear, Sorcerer.
constexpr int Weapon(int cls) {
    constexpr int ids[]={99900030,99900046,99900061,99900074,99900047,99900104,99900204};
    return cls>=0&&cls<7?ids[cls]:0;
}
constexpr int WeaponClass(int id) {
    for(int i=0;i<7;++i)if(Weapon(i)==id)return i;
    return -1;
}
constexpr MainAttribute Attribute(int cls) {
    return cls==1||cls==6?Magic:cls==4?Tao:cls==2?Stab:cls==3?Archery:Physical;
}
// The two exclusive destiny weapons reuse the native physical-upgrade byte.
// Conversion and equip rollback both interpret it as their dedicated attribute;
// ItemInfo v3 and persisted role blocks remain unchanged.
constexpr MainAttribute PhysicalByteAttribute(int id) {
    return id==99900061?Stab:id==99900074?Archery:Physical;
}
template<class Info> bool Initialize(Info& v,int id,int level) {
    const int cls=WeaponClass(id);
    if(cls<0||level<1||level>7)return false;
    v.m_byLevelupTimes=level;
    v.m_byLevelupPhyPoint=0;v.m_byLevelupMagPoint=0;v.m_byLevelupTaoPoint=0;
    if(Attribute(cls)==Magic)v.m_byLevelupMagPoint=level;
    else if(Attribute(cls)==Tao)v.m_byLevelupTaoPoint=level;
    else v.m_byLevelupPhyPoint=level;
    v.m_byLevelupTypeHidden=0;v.m_byLevelupPointHidden=0;
    return true;
}
struct Recipe { int material; int reward; int count=100; int previous=0; };
// Menu order is warrior, mage, taoist, rogue, archer, spear, sorcerer.
// 99990772/76 and 99971307 already belong to non-sorcerer equipment on this server.
inline constexpr int Equipment[3][5][7]={
    {
        {99990512,99990522,99990532,99990542,99990552,99990562,99990572},
        {99990516,99990526,99990536,99990546,99990556,99990566,99990576},
        {99950013,99950023,99950033,99950073,99950083,99950093,99950103},
        {99971201,99971202,99971203,99971204,99971205,99971206,99971207},
        {99961401,99961402,99961403,99961404,99961405,99961406,99961407}
    },{
        {99990712,99990722,99990732,99990742,99990752,99990762,99992007},
        {99990716,99990726,99990736,99990746,99990756,99990766,99992017},
        {99950014,99950024,99950034,99950074,99950084,99950094,99950104},
        {99971301,99971302,99971303,99971304,99971305,99971306,99992037},
        {99961501,99961502,99961503,99961504,99961505,99961506,99961507}
    },{
        {99992101,99992102,99992103,99992104,99992105,99992106,99992107},
        {99992111,99992112,99992113,99992114,99992115,99992116,99992117},
        {99992121,99992122,99992123,99992124,99992125,99992126,99992127},
        {99992131,99992132,99992133,99992134,99992135,99992136,99992137},
        {99961601,99961602,99961603,99961604,99961605,99961606,99961607}
    }
};
constexpr Recipe Exchange(int option) {
    if(option==51)return {91185,1500069};
    if(option<61 || option>227 || option%10<1 || option%10>7)return {};
    const int tier=option>=181?2:option>=131?1:0;
    const int slot=option/10-(tier==2?18:tier==1?13:6);
    if(slot<0 || slot>=5)return {};
    const int job=option%10-1;
    return {111005,Equipment[tier][slot][job],100*(tier+1),
            tier==0?0:Equipment[tier-1][slot][job]};
}
template<class Info> bool Plain(const Info& item) {
    if(item.m_Exclusive || item.m_dwRoleID || item.m_dwCostMoney || item.m_byLuck ||
       item.m_byLevelupTimes || item.m_byLevelupPhyPoint || item.m_byLevelupMagPoint ||
       item.m_byLevelupTaoPoint || item.m_byLevelupTypeHidden || item.m_byLevelupPointHidden ||
       item.m_dwSocketCombination)return false;
    for(auto v:item.m_wRune)if(v)return false;
    for(auto v:item.m_nSoulID)if(v)return false;
    for(int i=0;i<5;++i)if(item.GetRandomAttribute(i))return false;
    return true;
}
}}
