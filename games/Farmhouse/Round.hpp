#pragma once
#include "PlayerCharacter.hpp"
namespace farmhouse {
class Round {
    std::mt19937 rng;
    std::vector<Tile> reliefPosts;
    double reliefTimer=0;
    void relievePatrol(double dt);
    double verticalSpeed=0;
    double respawnDelay = 0;
    void advanceFrame(double,Tile,bool);
    bool allowed(const Beggar &, Tile) const;
    Tile chase(const Beggar &) const;
    bool hit();

  public:
    Round(unsigned seed, std::uint64_t level,Trio selected=showcase,unsigned patrolVariant=0);
    void tick(double dt, Tile direction, bool sprint, bool jump=false);
    bool grounded() const {return verticalSpeed==0 && hero.location.y<=town.supportAt(hero.location)+1e-8;}
    Town town;
    Bhai hero;
    std::array<bool, 3> invited{};
    std::vector<Beggar> pursuers;
    static constexpr size_t shiftSize=20;
    std::uint64_t waitingBeggars=0;
    int lives = 3;
    bool won = false, caughtByBishnoi = false;
    unsigned respawns = 0;
    int count() const { return int(std::count(invited.begin(), invited.end(), true)); }
};
} // namespace farmhouse
