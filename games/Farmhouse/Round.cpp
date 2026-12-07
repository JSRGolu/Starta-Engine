#include "Round.hpp"
#include <queue>
namespace farmhouse {
Round::Round(unsigned seed, std::uint64_t level,Trio selected,unsigned patrolVariant) : rng(layoutSeed(seed,level,patrolVariant+23)), town(seed,selected,level) {
    hero.place(town.home);
    std::vector<Tile> roads;
    for (int z = 0; z < town.height; ++z)
        for (int x = 0; x < town.width; ++x) {
            Tile p{x, z};
            if (town.street(p) && !town.safe(p))
                roads.push_back(p);
        }
    std::shuffle(roads.begin(), roads.end(), rng);
    auto limit = std::min<std::uint64_t>(level+3,shiftSize);
    waitingBeggars=level+3-limit;
    if(waitingBeggars)reliefPosts=roads;
    for (auto p : roads) {
        if (pursuers.size() >= limit)
            break;
        if (std::any_of(steps.begin(), steps.end(),
                        [&](Tile d) { return town.street(p + d) && !town.safe(p + d); }))
            pursuers.push_back({p, false, .4 + .1 * (rng() % 8)});
    }
    if (level >= 6) {
        for (auto p : roads)
            if (std::none_of(pursuers.begin(), pursuers.end(),
                             [&](auto &h) { return h.tile == p; })) {
                pursuers.push_back({p, true, 1});
                break;
            }
    }
}
// On crowded levels a new road beggar enters away from the camera as another leaves.
void Round::relievePatrol(double dt) {
    if(!waitingBeggars || (reliefTimer-=dt)>0)return;
    reliefTimer=1;
    for(auto& guard:pursuers) {
        if(guard.crossCountry || starta::length(guard.location-hero.location)<25)continue;
        auto first=rng()%reliefPosts.size();
        for(size_t j=0;j<reliefPosts.size();++j) {
            auto p=reliefPosts[(first+j)%reliefPosts.size()];
            if(distance(p,guard.tile)<4 || starta::length(position(p)-hero.location)<25 || !allowed(guard,p))continue;
            guard=Beggar(p,false,.5);
            --waitingBeggars;reliefTimer=6;
            return;
        }
    }
}
bool Round::allowed(const Beggar &h, Tile p) const {
    return (h.crossCountry ? town.open(p) : town.street(p)) && !town.safe(p) &&
           std::none_of(pursuers.begin(), pursuers.end(),
                        [&](auto &other) { return &h != &other && (other.tile == p || other.waypoint==p); });
}
Tile Round::chase(const Beggar &h) const {
    std::queue<std::pair<Tile, Tile>> q;
    q.push({h.tile, h.tile});
    std::vector<bool> seen(town.width * town.height);
    seen[town.index(h.tile)] = true;
    while (!q.empty()) {
        auto [p, first] = q.front();
        q.pop();
        for (auto d : steps) {
            auto b = p + d;
            if (!allowed(h, b) || seen[town.index(b)])
                continue;
            auto next = p == h.tile ? b : first;
            if (b == hero.tile)
                return next;
            seen[town.index(b)] = true;
            q.push({b, next});
        }
    }
    return h.tile;
}
bool Round::hit() {
    if(town.safe(hero.tile)) return false;
    auto catcher=std::find_if(pursuers.begin(),pursuers.end(),[&](const auto& h) {
        return std::hypot(h.location.x-hero.location.x,h.location.z-hero.location.z)<.64;
    });
    if(catcher==pursuers.end()) return false;
    caughtByBishnoi=catcher->crossCountry;
    --lives;
    ++respawns;
    hero.place(town.home);
    verticalSpeed=0;
    respawnDelay = .75;
    return true;
}
void Round::tick(double dt, Tile direction, bool sprint,bool jump) {
    if(jump && dt>0 && !won && lives && respawnDelay<=0 && grounded()) verticalSpeed=7.2;
    for(double left=dt;left>1e-9;left-=1./60)
        advanceFrame(std::min(left,1./60),direction,sprint);
}
void Round::advanceFrame(double dt,Tile direction,bool sprint){
    if(won||!lives)return;
    relievePatrol(dt);
    for(auto& h:pursuers){
        h.delay-=dt;
        auto destination=position(h.waypoint);
        if(starta::length(destination-h.location)<.001 && h.delay<=0){
            auto delta=hero.location-h.location;
            bool sees=starta::length(delta)<=9 && !town.safe(hero.tile) && (h.crossCountry||town.street(hero.tile));
            for(int j=1;sees && j<24;++j){
                auto p=h.location+delta*(j/24.);
                sees=town.open({int(std::floor(p.x/2.8+.5)),int(std::floor(-p.z/2.8+.5))});
            }
            h.speed=sees?9.:3.4;
            if(sees)h.waypoint=chase(h);
            else{
                auto first=rng()%4;for(unsigned n=0;n<4;++n){
                    auto p=h.tile+steps[(first+n)%4];if(allowed(h,p)){h.waypoint=p;break;}
                }
            }
            h.delay=sees?.06:.15;
            destination=position(h.waypoint);
        }
        auto delta=destination-h.location;
        h.advance(town,delta*std::min(1.,h.speed*dt/std::max(1e-9,starta::length(delta))));
    }
    if(hit())return;
    double moving=std::max(0.,dt-respawnDelay);respawnDelay=std::max(0.,respawnDelay-dt);
    auto heading=starta::Vec3{double(direction.x),0,-double(direction.z)};
    double floor=town.supportAt(hero.location);
    verticalSpeed-=22.*dt;
    hero.location.y+=verticalSpeed*dt;
    if(hero.location.y<=floor) {hero.location.y=floor; verticalSpeed=0;}
    hero.advance(town,starta::unit(heading,{})*((sprint?12.:8.)*moving),true);
    if(hit())return;
    for(int i=0;i<3;++i)if(hero.tile==town.guests[i])invited[i]=true;
    won=count()==3&&hero.tile==town.home;
}
} // namespace farmhouse
