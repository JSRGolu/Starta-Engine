#pragma once
#include "Town.hpp"
namespace farmhouse {
void growRoads(int width,int height,const std::array<Tile,4>& anchors,
               std::vector<unsigned char>& roads,std::mt19937&);
}
