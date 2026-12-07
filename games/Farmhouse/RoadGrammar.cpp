#include "RoadGrammar.hpp"
namespace farmhouse {
// Carve a randomized depth-first maze on odd cells. Every intervening wall is
// one whole tile, so the rendered buildings also block diagonal shortcuts.
void growRoads(int width,int height,const std::array<Tile,4>& sites,
               std::vector<unsigned char>& roads,std::mt19937& rng) {
    auto index=[&](Tile p){return p.z*width+p.x;};
    Tile start{1,sites[0].z|1};
    roads[index(start)]=1;
    std::vector<Tile> stack{start};
    while(!stack.empty()) {
        auto p=stack.back();
        auto dirs=steps;
        std::shuffle(dirs.begin(),dirs.end(),rng);
        bool extended=false;
        for(auto d:dirs) {
            Tile wall=p+d,next=wall+d;
            if(next.x<1 || next.x>=width-1 || next.z<1 || next.z>=height-1 || roads[index(next)])continue;
            roads[index(wall)]=roads[index(next)]=1;
            stack.push_back(next);
            extended=true;
            break;
        }
        if(!extended)stack.pop_back();
    }
    // Braid some dead ends back into the maze for escape routes around pursuers.
    // Keep the rest as wrong turns, and never erase a two-by-two block of walls.
    std::vector<Tile> ends;
    for(int z=1;z<height-1;z+=2)for(int x=1;x<width-1;x+=2) {
        Tile p{x,z};int degree=0;
        for(auto d:steps) degree+=roads[index(p+d)];
        if(degree==1)ends.push_back(p);
    }
    std::shuffle(ends.begin(),ends.end(),rng);
    for(size_t i=0;i<ends.size()*3/4;++i) {
        auto dirs=steps;
        std::shuffle(dirs.begin(),dirs.end(),rng);
        for(auto d:dirs) {
            auto wall=ends[i]+d,next=wall+d;
            if(next.x<1 || next.z<1 || next.x>=width-1 || next.z>=height-1 || roads[index(wall)])continue;
            roads[index(wall)]=1;
            break;
        }
    }
}
}
