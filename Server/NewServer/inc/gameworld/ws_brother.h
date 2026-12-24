#pragma once
class CRole;class CNpc;
namespace cqyh::brother {
bool Together(CRole*);
void Exit(CRole*);
bool Chat(CRole*,const char*,int);
bool CastFlag(CRole*,int spell,unsigned target);
void PanelAction(CRole*,const unsigned char*,unsigned);
bool AnswerCall(CRole*,int option);
void UpdateParty(CRole*,CRole* except=nullptr);
void Award(CRole*,int amount);
void Award(CRole*,int amount,int task);
void TeamAward(CRole*,int);
bool Same(CRole*,CRole*);
bool CreditWine(CRole*,CRole*);
int Total(CRole*);
int Members(CRole*);
bool Command(CRole*,CNpc*,int,int&);
void SendPanelSnapshot(CRole*,bool includeMembership);
}
