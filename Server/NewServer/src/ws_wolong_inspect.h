#pragma once
namespace cqyh::wolong {
// Only the game process can validate the live actor in this reserved range.
constexpr bool HumanId(unsigned id){return (id & 0xffff0000u)==0x08000000u;}
// Internal Gate -> GS discriminator. Ordinary WS20 clears all four CRCs.
// Never pass the client's CRC through as a discriminator.
inline constexpr unsigned IdentityQuery=0x574c0515u;
}
