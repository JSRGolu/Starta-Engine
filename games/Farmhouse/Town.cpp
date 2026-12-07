#include "Town.hpp"
#include "RoadGrammar.hpp"
#include <queue>
namespace farmhouse {
Ground Town::at(Tile p) const {
    return p.x < 0 || p.z < 0 || p.x >= width || p.z >= height ? Ground::Water : cells[index(p)];
}
bool Town::safe(Tile p) const {
    return distance(p, home) <= 2 ||
           std::any_of(guests.begin(), guests.end(), [&](Tile g) { return distance(p, g) <= 1; });
}
std::vector<int> Town::distances(Tile from) const {
    std::vector<int> result(cells.size(), -1);
    if (!open(from))
        return result;
    std::queue<Tile> q;
    q.push(from);
    result[index(from)] = 0;
    while (!q.empty()) {
        auto a = q.front();
        q.pop();
        for (auto step : steps) {
            auto b = a + step;
            if (open(b) && result[index(b)] < 0) {
                result[index(b)] = result[index(a)] + 1;
                q.push(b);
            }
        }
    }
    return result;
}

std::uint64_t Town::roadFingerprint()const{
    // Hash traversal geometry; recolouring an identical layout cannot bypass history.
    std::uint64_t key=width*257+height;
    for(size_t i=0;i<roads.size();++i) key=(key^(roads[i]+2*(cells[i]==Ground::Yard)))*1099511628211ULL;
    return key;
}
bool Town::twoApproaches(Tile goal)const{
    // A blocked cell on one witness path must never cut the guest off from home.
    auto field=distances(home);
    if(field[index(goal)]<10)return false;
    auto p=goal;
    while(p!=home){
        auto next=p;
        for(auto d:steps)if(open(p+d)&&field[index(p+d)]==field[index(p)]-1){next=p+d;break;}
        p=next;if(p==home)break;
        std::vector<bool> seen(cells.size());seen[index(p)]=true;seen[index(home)]=true;
        std::vector<Tile> queue{home};
        for(size_t i=0;i<queue.size()&&!seen[index(goal)];++i)for(auto d:steps){
            auto b=queue[i]+d;if(open(b)&&!seen[index(b)]){seen[index(b)]=true;queue.push_back(b);}
        }
        if(!seen[index(goal)])return false;
    }
    return true;
}
bool Town::windingRoutes() const {
    // A route with at most one turn must pass through one of the two rectangle corners.
    auto clearLane=[&](Tile a,Tile b) {
        Tile step{(b.x>a.x)-(b.x<a.x),(b.z>a.z)-(b.z<a.z)};
        while(a!=b) {a=a+step;if(!open(a))return false;}
        return true;
    };
    std::array<Tile,4> stops{home,guests[0],guests[1],guests[2]};
    for(size_t i=0;i<stops.size();++i) {
        auto cost=distances(stops[i]);
        for(size_t j=i+1;j<stops.size();++j) {
            Tile a=stops[i],b=stops[j];
            int length=cost[index(b)];
            if(length<0 || length>distance(a,b)+32)return false;
            for(Tile corner:{Tile{a.x,b.z},Tile{b.x,a.z}})
                if(clearLane(a,corner) && clearLane(corner,b))return false;
        }
    }
    return true;
}
double Town::supportAt(starta::Vec3 p) const {
    for(const auto& breaker:breakers) {
        auto delta=p-breaker.center(), half=breaker.halfSize();
        if(std::abs(delta.x)<half.x+.29 && std::abs(delta.z)<half.z+.29)
            return SpeedBreaker::height;
    }
    return 0;
}
Town::Town(unsigned seed,Trio selected,std::uint64_t level):attractions(selected){
    std::mt19937 rng(seed);
    width=30+int(rng()%8);height=25+int(rng()%8);
    cells.assign(width*height,Ground::Water);roads.assign(cells.size(),0);
    home={1,4+int(rng()%6)};
    std::array<Tile,4> anchors{{home,{width-6-int(rng()%5),4+int(rng()%5)},
        {width-5-int(rng()%7),height-6-int(rng()%4)},{5+int(rng()%5),height-6-int(rng()%4)}}};
    // Waterfront goals prefer the northern bank; station and field goals reserve
    // a longer approach. Site locations guide the road productions before building lots.
    std::array<int,3> order{0,1,2};
    std::shuffle(order.begin(),order.end(),rng);
    auto waterfront=[&](int n){auto v=catalogue[selected[n]].venue;return v==Venue::Dock||v==Venue::Steps;};
    std::stable_sort(order.begin(),order.end(),[&](int a,int b){return waterfront(a)<waterfront(b);});
    for(int k=0;k<3;++k){
        auto n=order[k];auto& site=anchors[k+1];auto v=catalogue[selected[n]].venue;
        if(waterfront(n)&&k>0)site.z=height-5;
        if(v==Venue::Field || v==Venue::Station)site.x=std::clamp(site.x+2,5,width-5);
        guests[n]=site;
    }
    growRoads(width,height,anchors,roads,rng);
    // Subdivide frontage into buildings; leave undeveloped land beyond the last lane as woodland.
    for(int z=1;z<height-1;++z)for(int x=1;x<width-1;++x){
        Tile p{x,z};auto i=index(p);
        if(roads[i]){cells[i]=Ground::Yard;continue;}
        for(auto d:steps)if(roads[index(p+d)]){
            cells[i]=rng()%4?Ground::House:Ground::TreeHouse;break;
        }
    }
    // The centre and east/west aisles remain passable. All solid landmark art
    // sits on these reserved cells, shared by drawing, navigation and collision.
    for(int n=0;n<3;++n){
        auto g=guests[n];auto venue=catalogue[attractions[n]].venue;
        for(int dz=-2;dz<=2;++dz)for(int dx=-3;dx<=3;++dx){
            Tile p=g+Tile{dx,dz};auto i=index(p);
            bool footprint=dz>0&&std::abs(dx)<=2;
            cells[i]=footprint?(venue==Venue::Dock||venue==Venue::Steps?Ground::Basin:Ground::Landmark):Ground::Yard;
            roads[i]=!footprint;
        }
    }
    for(int n=0;n<3;++n){
        auto site=guests[n];auto venue=catalogue[attractions[n]].venue;
        if(venue==Venue::Dock||venue==Venue::Steps){
            // Extend the water behind the quay up to the next crossing or town boundary.
            for(int x=site.x-2;x<=site.x+2;++x)for(int z=site.z+3;z<height;++z){
                if(roads[index({x,z})])break;
                cells[index({x,z})]=Ground::Basin;
            }
        }else if(venue==Venue::Market||venue==Venue::Station||venue==Venue::Field){
            for(int dx=-4;dx<=4;++dx){
                Tile p{std::clamp(site.x+dx,1,width-2),site.z-1};cells[index(p)]=Ground::Yard;roads[index(p)]=1;
            }
        }
    }
    for(int z=-1;z<=1;++z)for(int x=0;x<=1;++x){
        auto i=index(home+Tile{x,z});roads[i]=1;cells[i]=Ground::Yard;
    }
    // Select crossings on actual home-to-guest routes. Keep approaches clear on both sides.
    auto cost=distances(home);
    for(auto guest:guests) if(cost[index(guest)]<0) {
        // Bridge a severed approach around the building/basin through adjacent lots.
        std::vector<int> parent(cells.size(),-1);
        std::vector<Tile> queue{guest}; parent[index(guest)]=index(guest);
        for(size_t i=0;i<queue.size();++i) {
            auto p=queue[i];int current=index(p);
            if(cost[current]>=0) {
                while(current!=index(guest)) {
                    cells[current]=Ground::Yard; roads[current]=1;
                    current=parent[current];
                }
                cost=distances(home);break;
            }
            for(auto d:steps) {
                auto b=p+d;
                if(b.x<1 || b.z<1 || b.x>=width-1 || b.z>=height-1)continue;
                auto n=index(b);
                if(parent[n]>=0 || cells[n]==Ground::Basin || cells[n]==Ground::Landmark)continue;
                parent[n]=current; queue.push_back(b);
            }
        }
    }
    // Landmark footprints can seal a small side lane. Reclaim isolated lots as woodland.
    for(size_t i=0;i<cells.size();++i) if(cells[i]==Ground::Yard && cost[i]<0) {
        cells[i]=Ground::Water; roads[i]=0;
    }
    std::vector<SpeedBreaker> candidates;
    for(auto guest:guests) {
        Tile p=guest;
        while(cost[index(p)]>0) {
            Tile next=p;
            for(auto dir:steps) if(open(p+dir) && cost[index(p+dir)]==cost[index(p)]-1) {
                next=p+dir;
                if(street(p) && street(next) && street(next+dir) && !safe(p) && !safe(next))
                    candidates.push_back({p,dir});
                break;
            }
            p=next;
        }
    }
    std::shuffle(candidates.begin(),candidates.end(),rng);
    for(auto candidate:candidates) {
        if(std::none_of(breakers.begin(),breakers.end(),[&](const auto& other) {
            return distance(candidate.start,other.start)<6;
        })) breakers.push_back(candidate);
        if(breakers.size()==8) break;
    }
}
} // namespace farmhouse
