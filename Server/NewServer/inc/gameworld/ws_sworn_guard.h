#pragma once
#ifndef _ROBOT
#include "game_world.h"
#include "role.h"
#include "ws_brother.h"
#include <limits>
#include <map>

namespace cqyh::brother::guard {

// 19012 (caster) and 19013 (protected brother) are one ten-second effect.
// Keep only IDs between hits. Never retain role pointers across logins.
struct Link {
    UINT32 owner, target, ownerSession, targetSession;
    INT32 scene, grade;
    INT64 expires;
};

inline std::map<UINT32, Link>& Links()
{
    static std::map<UINT32, Link> links;
    return links;
}

inline void Erase(Link link)
{
    Links().erase(link.owner);
    Links().erase(link.target);
}

inline void Cancel(CRole* role)
{
    if (!role) return;
    const auto it = Links().find(role->GetObjID());
    if (it == Links().end()) return;
    const Link& link = it->second;
    const UINT32 session = role->GetObjID() == link.owner ? link.ownerSession : link.targetSession;
    if (role->GetSessionID() == session) Erase(link);
}

inline bool Ready(CRole* role)
{
    return role && role->GetState() == rsPlaying && role->GetSessionID() && role->GetScene() &&
           !role->IsLoading() && !role->IsDeleteSelf() && !role->IsDead() && role->GetHp() > 0;
}

inline const Link* Active(CRole* role)
{
    const auto it = Links().find(role->GetObjID());
    if (it == Links().end()) return nullptr;
    const Link& link = it->second;
    auto& world = CGameWorld::GetInstance();
    CRole* owner = world.FindValidRole(link.owner);
    CRole* target = world.FindValidRole(link.target);
    if (world.GetGameFrame() >= link.expires || !Ready(owner) || !Ready(target) ||
        owner->GetSessionID() != link.ownerSession || target->GetSessionID() != link.targetSession ||
        owner->GetSceneID() != link.scene || owner->GetScene() != target->GetScene() || !Same(owner, target)) {
        Erase(link);
        return nullptr;
    }
    return role == owner || role == target ? &link : nullptr;
}

inline bool Apply(CRole* owner, CRole* target, int grade)
{
    constexpr INT64 range = INT64(10) * GRID_WIDTH;
    if (grade < 0 || grade > 4 || !Ready(owner) || !Ready(target) ||
        owner == target || owner->GetScene() != target->GetScene() ||
        owner->GetDistance3D(target) > range * range || !Same(owner, target) ||
        Active(owner) || Active(target)) return false;
    auto& world = CGameWorld::GetInstance();
    if (world.FindValidRole(owner->GetObjID()) != owner ||
        world.FindValidRole(target->GetObjID()) != target) return false;
    const Link link{owner->GetObjID(), target->GetObjID(), owner->GetSessionID(), target->GetSessionID(),
                    owner->GetSceneID(), grade, world.GetGameFrame() + CONVERT_TIME(10000)};
    Links().emplace(link.owner, link);
    Links().emplace(link.target, link);
    return true;
}

template<class Value>
inline Value Incoming(CCharacter* victim, Value damage)
{
    if (damage <= 0 || !victim || victim->GetObjType() != otRole || Links().empty()) return damage;
    CRole* role = static_cast<CRole*>(victim);
    const Link* link = Active(role);
    if (!link) return damage;
    static constexpr int ownerRate[] = {130, 130, 125, 125, 115};
    static constexpr int targetRate[] = {90, 85, 80, 75, 65};
    const int rate = link->owner == role->GetObjID() ? ownerRate[link->grade] : targetRate[link->grade];
    const Value limit = (std::numeric_limits<Value>::max)();
    const Value tail = (damage % 100) * rate / 100;
    if (damage / 100 > (limit - tail) / rate) return limit;
    const Value scaled = damage / 100 * rate + tail;
    return scaled > 0 ? scaled : 1;
}

} // namespace cqyh::brother::guard
#endif
