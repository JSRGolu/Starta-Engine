#pragma once
#include "Round.hpp"
#include <memory>
#include <stop_token>
namespace farmhouse {
struct RouteInput {Tile movement; bool jump;};
// Replay drives the same inputs, collision shapes, captures and victory condition as a real game.
bool replayRoute(Round round,unsigned first=0,std::vector<RouteInput>* commands=nullptr,std::stop_token cancel={});
std::unique_ptr<Round> buildPlayable(unsigned campaignSeed,std::uint64_t level,std::stop_token cancel={},std::vector<std::uint64_t> recent={});
}
