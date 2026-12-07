#include "LevelBuilder.hpp"
namespace farmhouse {
bool replayRoute(Round r,unsigned first,std::vector<RouteInput>* commands,std::stop_token cancel){
    if(commands)commands->clear();
    Tile waypoint=r.hero.tile,goal=waypoint;
    std::vector<int> costs;
    unsigned resets=0;
    const size_t tickBudget=std::max<size_t>(15000,r.town.width*size_t(r.town.height)*8);
    for(size_t tick=0;tick<tickBudget && !r.won && r.lives;++tick){
        if(cancel.stop_requested())return false;
        if(resets!=r.respawns){resets=r.respawns;waypoint=r.hero.tile;costs.clear();}
        Tile target=r.town.home;
        for(unsigned j=0;j<3;++j){auto i=(j+first)%3;if(!r.invited[i]){target=r.town.guests[i];break;}}
        if(goal!=target || costs.empty()){goal=target;costs=r.town.distances(goal);}
        auto offset=position(waypoint)-r.hero.location;
        if(std::hypot(offset.x,offset.z)<.11){
            int best=costs[r.town.index(r.hero.tile)];if(best<0)return false;
            for(auto d:steps){auto p=r.hero.tile+d;if(!r.town.open(p))continue;
                int v=costs[r.town.index(p)];if(v>=0 && v<best){best=v;waypoint=p;}
            }
        }
        auto d=position(waypoint)-r.hero.location;Tile input{};
        if(std::abs(d.x)>.11)input.x=d.x>0?1:-1;
        else if(std::abs(d.z)>.11)input.z=d.z<0?1:-1;
        auto ahead=r.hero.location+starta::Vec3{double(input.x),0,-double(input.z)}*.75;
        bool jump=r.grounded() && r.town.supportAt(ahead)>r.hero.location.y;
        if(commands)commands->push_back({input,jump});
        r.tick(1./60,input,true,jump);
    }
    return r.won && r.lives>0;
}
std::unique_ptr<Round> buildPlayable(unsigned seed,std::uint64_t level,std::stop_token cancel,std::vector<std::uint64_t> recent){
    auto trio=drawAttractions(seed,level);
    for(unsigned attempt=0;!cancel.stop_requested();++attempt){
        auto round=std::make_unique<Round>(layoutSeed(seed,level,attempt),level,trio);
        auto& t=round->town;
        if(t.breakers.empty() || round->pursuers.size()+round->waitingBeggars!=level+3+(level>=6) || !t.windingRoutes())continue;
        if(std::find(recent.begin(),recent.end(),t.roadFingerprint())!=recent.end())continue;
        if(!std::all_of(t.guests.begin(),t.guests.end(),[&](Tile g){return t.twoApproaches(g);}))continue;
        bool spaced=true;
        for(int i=0;i<3;++i)for(int j=0;j<i;++j)spaced &= distance(t.guests[i],t.guests[j])>=10;
        if(!spaced)continue;
        // Repair an unfair patrol placement once before replacing good geometry.
        for(unsigned variant=0;variant<2;++variant){
            if(variant)round=std::make_unique<Round>(layoutSeed(seed,level,attempt),level,trio,variant);
            for(unsigned order=0;order<3;++order)if(replayRoute(*round,order,nullptr,cancel))return round;
        }
    }
    return {}; // Scene owner cancelled its pending level.
}
}
