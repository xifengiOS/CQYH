#pragma once
class CNpc;
class CRole;
class CSpell;
class CScene;
namespace cqyh::wolong {
constexpr bool Template(int id){return id>=4200 && id<=4299;}
void Tick();
unsigned Target(unsigned);
CSpell* Known(CNpc*,int job,int spell);
constexpr bool IsLord(int id){return id==4298 || id==4299;}
void MaintainGiant(CNpc*);
void Think(CNpc*);
void Setup(CNpc*);
bool IsHuman(CNpc*);
bool Transfer(CRole*,CNpc*);
void Arrive(CRole*,CScene*);
void Cancel(CRole*);
void Look(CNpc*,CRole*);
}
