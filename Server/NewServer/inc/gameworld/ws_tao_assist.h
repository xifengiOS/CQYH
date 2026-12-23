#pragma once

namespace cqyh::tao_assist {
// CastSpell synchronously constructs its instance, even with a zero wind-up.
// Limit the tag to that single creation. Never infer automation from a skill
// ID or a saved F12 switch, both of which are also used for manual casts.
class Origin {
    inline static thread_local Origin* current = nullptr;
    Origin* previous;
    unsigned role;
    int spell;
public:
    Origin(unsigned actor, int id) : previous(current), role(actor), spell(id) { current=this; }
    ~Origin() { current=previous; }
    Origin(const Origin&)=delete;
    Origin& operator=(const Origin&)=delete;
    static bool Take(unsigned actor,int id) {
        if(!current || !actor || current->role!=actor || current->spell!=id)return false;
        current->role=0;
        return true;
    }
};

// Two frames of recovery at 16 Hz. Never discard a late rune/summon event.
// The game loop processes extra casts before testing the recovery timer.
constexpr int Recovery(int original,int prepare,int lastEffect) {
    const int tail=lastEffect-prepare;
    const int limit=tail>2?tail:2;
    return original<limit?original:limit;
}
}
