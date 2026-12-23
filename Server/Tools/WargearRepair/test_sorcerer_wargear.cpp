#include "ws_wargear_policy.h"
#include <cstdio>
using namespace cqyh::wargear;

constexpr bool checkClasses() {
    constexpr int order[] = {clsWarrior, clsMage, clsTaoist, clsRogue, clsArcher, clsSpear};
    for (int cls = clsPlayerBegin; cls < clsPlayerEnd; ++cls) {
        for (int i = 0; i < 22; ++i) {
            const int id = 99999100 + i;
            const bool allowed = i < 12 ? cls == order[i/2] :
                                 i < 18 ? cls == order[i-12] :
                                 i == 18 || cls == clsSorcerer;
            if (!Equipment(id) || ClassAllowed(id, cls) != allowed) return false;
        }
        if (ClassAllowed(422, cls) != (cls == clsWarrior)) return false;
    }
    return !Equipment(99999099) && !Equipment(99999122);
}

constexpr bool checkRecovery(int id, int hp, int mp) {
    const auto e = Data(id);
    if (e.hp != hp || e.mp != mp || e.tao || e.arrow || e.flat || e.hitHeal || e.hitBonus)
        return false;
    for (int energy = 0; energy <= hp + mp + 1; ++energy) {
        for (int h = 0; h <= hp + 1; ++h) {
            for (int m = 0; m <= mp + 1; ++m) {
                const int a = Recovery(e.hp, h, energy);
                const int b = Recovery(e.mp, m, energy - a);
                const int demand = (h < hp ? h : hp) + (m < mp ? m : mp);
                if (a < 0 || a > h || a > hp || b < 0 || b > m || b > mp ||
                    a + b != (demand < energy ? demand : energy) ||
                    (b > 0 && a < h && a < hp)) return false;
            }
        }
    }
    return true;
}
static_assert(checkClasses());
static_assert(checkRecovery(99999119, 10, 15));
static_assert(checkRecovery(99999120, 10, 15));
static_assert(checkRecovery(99999121, 15, 21));
int main() { std::puts("PASS class matrix and sorcerer recovery budgets"); }

#include "ws_wargear_energy.h"
constexpr bool checkLegacy(int id, int capacity, int current, int maximum, int expected, int expectedMax) {
    for (int load = 0; load < 2; ++load) {
        NormalizeLegacyEnergy(id, capacity, current, maximum);
        if (current != expected || maximum != expectedMax) return false;
    }
    return true;
}
static_assert(checkLegacy(99999119, 40000, 40000000, 40000000, 40000, 40000));
static_assert(checkLegacy(99999119, 40000, 20000000, 40000000, 20000, 40000));
static_assert(checkLegacy(99999119, 40000, 1, 40000000, 1, 40000));
static_assert(checkLegacy(99999119, 40000, 0, 40000000, 0, 40000));
static_assert(checkLegacy(99999120, 100000, 99999950, 100000000, 100000, 100000));
static_assert(checkLegacy(99999120, 100000, 45000000, 90000000, 50000, 100000));
static_assert(checkLegacy(99999120, 100000, 99975, 100000, 99975, 100000));
static_assert(checkLegacy(99999121, 280000, 300000, 300000, 300000, 300000));
static_assert(checkLegacy(99999118, 80000, 90000, 90000, 90000, 90000));
