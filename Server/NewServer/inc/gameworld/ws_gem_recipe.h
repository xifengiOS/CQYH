#pragma once
namespace cqyh::gems {
struct Recipe {int input,output;const char8_t* name;};
// Shipping soul.txt: rows describe the result; UpgradeSoulID is the ingredient.
inline constexpr Recipe Recipes[]={
    {10110,10111,u8"驭朱灵石1级"},
    {10120,10121,u8"命朱灵石1级"},
    {10210,10211,u8"新阳灵石1级"},
    {10220,10221,u8"守阳灵石1级"},
    {10310,10311,u8"透蓝灵石1级"},
    {10320,10321,u8"蔚蓝灵石1级"},
    {10410,10411,u8"盈绿灵石1级"},
    {10420,10421,u8"精绿灵石1级"},
    {10510,10511,u8"韧紫灵石1级"},
    {10520,10521,u8"纯紫灵石1级"},
    {10620,10621,u8"深灰灵石1级"},
    {10720,10721,u8"橙黄灵石1级"},
    {10820,10821,u8"赤褐灵石1级"},
    {11000,11001,u8"青翠灵石1级"},
    {11100,11101,u8"双抗多彩灵石1级"},
    {11130,11131,u8"神血多彩灵石1级"},
};
constexpr int Count=sizeof(Recipes)/sizeof(Recipes[0]);
constexpr int Price=5000000, Required=10, LuckItem=91117, MaxLuck=30;
constexpr int Rate(int luck){return 1000+300*luck;}
constexpr bool Win(int luck,int roll){
    return luck>=0 && luck<=MaxLuck && roll>=0 && roll<Rate(luck);
}
static_assert(Rate(MaxLuck)==10000);
}
