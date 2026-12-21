#pragma once
#include "role.h"
#include "spell.h"

namespace cqyh { namespace magic_rejection {
// An explicit invalid unit must never degrade into a scan at its feet.
// Keep genuine coordinate attacks, areas and friendly spells independent.
inline bool CanMiss(CRole* role, CSpell* spell)
{
    if (role->GetClass()!=clsMage && role->GetClass()!=clsTaoist) return false;
    const auto atk=spell->GetAttr(satAttackType);
    const auto range=spell->GetAttr(satRangeType);
    const auto lock=spell->GetAttr(satLockType);
    return (atk==spatMag || atk==spatTao)
        && (range==sprtSingle || range==sprtGridSingle)
        && (lock==spltSmartPos || lock==spltObject)
        && spell->GetAttr(satPrepareType)==spptPrepared
        && !spell->GetAttr(satIgnoreClientTarget)
        && spell->GetAttr(satTargetRelationship)==(1<<sptrEnemy);
}

// A vanished object is not a request to attack the replacement on that tile.
inline bool LostUnit(CRole* role, CSpell* spell, UINT32 id, CCharacter* target)
{
    return id && (!target || target->GetScene()!=role->GetScene()) && CanMiss(role,spell);
}
}}
