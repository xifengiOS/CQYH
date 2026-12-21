#pragma once
class CRole;
class CCharacter;
namespace ExternalMessage { struct C2G_CAST_SPELL_EX; }
namespace cqyh { namespace sorcerer_auto {
// True when battle owns selection, including pickup and temporary pauses.
bool BattleOwnsSelection(CRole* role);
bool TryBattlePoison(CRole* role, CCharacter* target);
void Frame(CRole* role);
void Forget(CRole* role);
void Cancel(CRole* role, int spell);
bool DeferManual(CRole* role, const ExternalMessage::C2G_CAST_SPELL_EX& request);
}}
