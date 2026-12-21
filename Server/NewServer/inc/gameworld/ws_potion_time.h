#pragma once
#include "spell_def.h"
#include "scene_def.h"

namespace cqyh::potion {
constexpr int DurationMs=600;
inline bool Shared(int key) { return key==MakeCoolDownID(COOLDOWN_GROUP,103); }
inline bool Precise(int key,int frames) {
    // Only the four instant medicines and their shared timer have the 600 ms rule.
    return frames==DurationMs*GAME_FPS/1000 &&
        (Shared(key) || (key>=MakeCoolDownID(COOLDOWN_ITEM,351) && key<=MakeCoolDownID(COOLDOWN_ITEM,354)));
}
}
