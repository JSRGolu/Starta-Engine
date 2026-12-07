#pragma once
#include <array>
#include <cstdint>
namespace farmhouse {
enum class Venue { Dock, Field, Textile, Plaza, Station, Fair, Steps, Well, Workshop, Stage, Market, Gallery };
struct Attraction {const char* name; const char* region; Venue venue;};
using Trio=std::array<unsigned,3>;
inline constexpr Trio showcase{7,17,23};
extern const std::array<Attraction,24> catalogue;
Trio drawAttractions(unsigned campaignSeed,std::uint64_t level);
unsigned layoutSeed(unsigned campaignSeed,std::uint64_t level,unsigned attempt);
}
