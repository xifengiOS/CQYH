#pragma once
#include <string>

class CRole;
namespace cqyh::sworn_assist {
// Snapshots contain only appearance, attributes and basic combat spell ranks.
// No login, inventory ownership, equipment instances or persistent hero state.
std::string Capture(CRole* member);
bool Summon(CRole* owner, unsigned memberId, const std::string& snapshot, int seconds);
void Dismiss(CRole* owner, unsigned memberId);
// Implemented by the membership service, including disband and member changes.
bool StillMember(CRole* owner, unsigned memberId);
}
