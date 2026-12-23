#pragma once
namespace cqyh { namespace wargear {
// Older saves used EQUIP durability units, including random durability rolls.
// Retain the remaining fraction, rounding a positive remainder up to one charge.
constexpr void NormalizeLegacyEnergy(int id, int capacity, int& current, int& maximum)
{
    if ((id != 99999119 && id != 99999120) || capacity <= 0 || maximum <= capacity)
        return;
    current = current <= 0 ? 0 : current >= maximum ? capacity :
        static_cast<int>((static_cast<long long>(current) * capacity + maximum - 1) / maximum);
    maximum = capacity;
}
}}
