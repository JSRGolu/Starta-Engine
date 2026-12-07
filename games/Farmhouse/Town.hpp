#pragma once
#include "core/Math.hpp"
#include <array>
#include "Attractions.hpp"
#include <random>
#include <vector>
namespace farmhouse {
struct Tile {
    int x{}, z{};
    bool operator==(const Tile &) const = default;
    Tile operator+(Tile b) const { return {x + b.x, z + b.z}; }
};
inline constexpr std::array<Tile, 4> steps{{{1, 0}, {0, 1}, {-1, 0}, {0, -1}}};
inline int distance(Tile a, Tile b) { return std::abs(a.x - b.x) + std::abs(a.z - b.z); }
inline starta::Vec3 position(Tile p) { return {p.x * 2.8, 0, -p.z * 2.8}; }
enum class Ground { Water, Yard, House, TreeHouse, Landmark, Basin };
struct SpeedBreaker {
    Tile start, direction;
    static constexpr double height=.38, halfDepth=.23;
    starta::Vec3 center() const {return (position(start)+position(start+direction))*.5;}
    starta::Vec3 halfSize() const {return direction.x ? starta::Vec3{halfDepth,height/2,1.4}
                                                       : starta::Vec3{1.4,height/2,halfDepth};}
};
class Town {
  public:
    explicit Town(unsigned seed,Trio selected=showcase,std::uint64_t level=1);
    Trio attractions;
    std::vector<SpeedBreaker> breakers;
    double supportAt(starta::Vec3 p) const;
    std::uint64_t roadFingerprint()const;
    bool windingRoutes() const;
    bool twoApproaches(Tile goal) const;
    int width = 0, height = 0;
    Tile home;
    std::array<Tile, 3> guests;
    Ground at(Tile p) const;
    bool open(Tile p) const { return at(p) == Ground::Yard; }
    bool street(Tile p) const { return open(p) && roads[index(p)]; }
    bool safe(Tile p) const;
    std::vector<int> distances(Tile from) const;
    int index(Tile p) const { return p.z * width + p.x; }

  private:
    std::vector<Ground> cells;
    std::vector<unsigned char> roads;
};
} // namespace farmhouse
