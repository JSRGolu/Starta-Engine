#pragma once
#include <random>
#include <vector>
namespace farmhouse {
struct Point {
    double x, z;
};
/// Learn connector-compatible orthogonal paths from the 2D game's twelve-corner outline.
std::vector<Point> generateOutline(std::mt19937 &);
} // namespace farmhouse
