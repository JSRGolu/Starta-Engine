#include "Farmhouse/FarmhouseGame.hpp"
#include <iostream>
#include <set>
#include <thread>
namespace {
using namespace farmhouse;
void require(bool condition, const char *message) {
    if (!condition)
        throw std::runtime_error(message);
}
void layouts() {
    std::set<std::string> maps;
    for (unsigned seed = 1; seed <= 80; ++seed) {
        Town a(seed), b(seed);
        require(a.width>=30 && a.width<=37 && a.height>=25 && a.height<=32,"Compact town bounds");
        auto dist = a.distances(a.home);
        require(a.home == b.home && a.guests == b.guests, "Seed replay");
        std::string fingerprint;
        for (int z = 0; z < a.height; ++z)
            for (int x = 0; x < a.width; ++x) {
                Tile p{x, z};
                require(a.at(p) == b.at(p), "Map replay");
                if (a.open(p))
                    require(dist[a.index(p)] >= 0, "Unreachable land");
                fingerprint.push_back(char('0' + int(a.at(p))));
            }
        for (int i = 0; i < 3; ++i) {
            require(a.open(a.guests[i]) && dist[a.index(a.guests[i])] > 0, "Inaccessible guest");
            for (int j = 0; j < i; ++j)
                require(a.guests[i] != a.guests[j], "Duplicate guest");
        }
        maps.insert(fingerprint);
    }
    require(maps.size() == 80, "Distinct neighbourhoods");
}
void hazards() {
    Round r(42, 1);
    require(!r.pursuers.empty(), "Missing patrols");
    r.invited[0] = true;
    for (int lives = 2; lives >= 0; --lives) {
        for (auto &h : r.pursuers)
            h.delay = 5;
        r.hero.place(r.pursuers[0].tile);
        r.tick(1. / 60, {0, 0}, false);
        require(r.lives == lives && r.hero.tile == r.town.home && r.invited[0], "Catch and respawn");
    }
    r.tick(1., {1, 0}, true);
    require(r.lives == 0 && !r.won, "Loss is terminal");
}
void animation() {
    struct Stage : starta::Scene { void build() override {} } stage;
    for(auto type:{Figure::Bhai,Figure::Pursuer,Figure::Bishnoi,Figure::Guest}) {
        auto first=stage.entities().size();
        CharacterRig rig(stage,makeFigure(type),type,{},0);
        auto& parts=stage.entities();
        auto headY=parts[first+1]->transform.position.y;
        for(int i=0;i<20;++i) require(!rig.pose({},1./60),"Idle footstep");
        require(parts[first+1]->transform.position.y!=headY,"Frozen idle pose");
        int contacts=0;
        for(int i=1;i<=60;++i) contacts+=rig.pose({0,0,-8.*i/60},1./60);
        require(contacts>=3 && contacts<=5,"Walk footfall timing");
        require(parts[first+3]->transform.rotation.x*parts[first+5]->transform.rotation.x<0,"Legs must alternate");
        require(!rig.pose({100,0,100},1./60,true),"Respawn emitted a footstep");
        rig.show(false);
        for(auto i=first;i<parts.size();++i) require(!parts[i]->mesh->visible,"Visible collected mesh");
    }
}
void continuousMotion(){
    FarmhouseGame game(std::make_shared<Campaign>(Campaign{42,1}));
    game.build();
    auto home=game.state().hero.tile;
    Tile direction{};
    for(auto d:steps) if(game.state().town.open(home+d)){direction=d;break;}
    auto start=game.state().hero.location;
    auto cameraOffset=game.rig.camera.position-start;
    auto heading=game.rig.camera.forward();
    starta::GameInput input;
    input.movement.right=direction.x;input.movement.forward=direction.z;
    for(double dt:{1./144,1./30,1./60,1./75}){
        auto old=game.state().hero.location;
        game.tick(dt,input);
        auto p=game.state().hero.location;
        require(std::abs(starta::length(p-old)-8*dt)<1e-9,"Variable frame travel");
        require(starta::length(game.rig.camera.position-p-cameraOffset)<1e-9 &&
                starta::length(game.rig.camera.forward()-heading)<1e-9,"Camera pose drift");
    }
    auto released=game.state().hero.location;
    game.tick(.03,{});
    require(game.state().hero.location==released && game.state().hero.tile==home,"Release between tile centres");
    Round r(42,1);r.pursuers.clear();
    for(int z=1;z<r.town.height;++z)for(int x=1;x<r.town.width;++x){
        Tile cell{x,z};
        if(!r.town.open(cell)||!r.town.open({x+1,z})||!r.town.open({x,z+1}))continue;
        r.hero.tile=cell;r.hero.location=position(cell);
        r.tick(.04,{1,1},true);
        auto delta=r.hero.location-position(cell);
        require(delta.x>0 && delta.z<0 && std::abs(starta::length(delta)-.48)<1e-8,"Diagonal sprint speed");
        return;
    }
    throw std::runtime_error("No diagonal fixture");
}
void roadCrossings() {
    Round r(42,1);
    r.pursuers.clear();
    require(r.town.width>=30 && r.town.width<=37 && r.town.height>=25 && r.town.height<=32 && !r.town.breakers.empty(),"Town scale and crossings");
    auto b=r.town.breakers.front();
    for(bool sprint:{false,true}) {
        r.hero.place(b.start);
        for(int i=0;i<30;++i)r.tick(1./60,b.direction,sprint);
        require(r.hero.tile==b.start && r.grounded(),"Grounded player crossed a speed breaker");
        r.tick(1./60,b.direction,sprint,true);
        auto first=r.hero.location.y;
        r.tick(1./60,b.direction,sprint,true);
        require(first>0 && r.hero.location.y<2*first,"Midair jump reset the launch");
        for(int i=0;i<55;++i)
            r.tick(1./60,r.hero.tile==b.start?b.direction:Tile{},sprint);
        require(r.hero.tile==b.start+b.direction && r.grounded(),"Jump failed to cross or land");
        r.hero.place(b.start);
    }
}
void nationalCampaign(){
    std::set<unsigned> all;auto previous=showcase;
    require(drawAttractions(77,1)==showcase,"Showcase draw");
    for(unsigned level=2;level<=17;++level){
        auto trio=drawAttractions(77,level);auto key=trio,last=previous;
        std::sort(key.begin(),key.end());std::sort(last.begin(),last.end());
        require(key!=last && key[0]!=key[1] && key[1]!=key[2],"Duplicate attraction draw");
        previous=trio;
        auto r=buildPlayable(77,level);
        require(std::count_if(r->pursuers.begin(),r->pursuers.end(),[](const auto& h){return !h.crossCountry;})==level+3,"Beggars must increase each level");
        require(r->town.windingRoutes(),"Direct objective shortcut or excessive detour");
        require(r->town.attractions==trio,"Retry changed selected attractions");
        for(int n=0;n<3;++n){
            all.insert(trio[n]);require(r->town.twoApproaches(r->town.guests[n]),"Chokepoint");
        }
        if((level-1)%8==0){require(all.size()==24,"Incomplete regional rotation");all.clear();}
    }
    Round late(42,500);
    require(late.town.width<=37 && late.town.height<=32 && late.pursuers.size()==21 && late.waitingBeggars==483,"Compact late-level shifts");
    late.tick(1./60,{},false);
    require(late.waitingBeggars==482,"Relief patrol did not enter");
    Round r(42,1);
    auto& h=r.pursuers.front();h.delay=0;auto old=h.location;
    r.tick(1./120,{},false);
    auto travel=starta::length(h.location-old);
    require(travel>0 && travel<.1 && h.tile!=h.waypoint,"Patrol jumped or froze");
    require(r.lives==3,"Remote capture");
}

void play() {
    auto campaign = std::make_shared<Campaign>(Campaign{42, 1});
    FarmhouseGame game(campaign);
    game.build();
    bool returning=false;std::vector<RouteInput> commands;
    bool proved=false;
    for(unsigned order=0;order<3 && !proved;++order)proved=replayRoute(game.state(),order,&commands);
    require(proved,"Scene has no verified gameplay witness");
    for(auto command:commands){
        starta::GameInput input; input.jump=command.jump;input.movement.forward=command.movement.z;input.movement.right=command.movement.x;
        input.movement.sprint=true;game.tick(1./60,input);
        returning |= game.state().count()==3 && !game.state().won;
    }
    require(returning && game.state().won && game.state().hero.tile == game.state().town.home,
            "Homecoming");
    auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(15);
    while(campaign->level==1 && std::chrono::steady_clock::now()<deadline){
        game.tick(1./60,{});std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    require(campaign->level == 2 && game.state().count() == 0 && game.state().lives == 3,
            "Next neighbourhood");
    FarmhouseGame replay(campaign);
    replay.build();
    require(replay.state().town.guests == game.state().town.guests, "Same level restart");
}
} // namespace
int main() {
    try {
        layouts();
        std::cout
            << "PASS 80 distinct repeatable layouts, all guests and walkable tiles reachable\n";
        hazards();
        std::cout << "PASS three lives, retained invitations, farmhouse respawn and game over\n";
        animation();
        std::cout<<"PASS all four character rigs, idle breathing, alternating stride, footfalls and respawn\n";
        continuousMotion();
        std::cout<<"PASS continuous movement, diagonal sprint, immediate stop and stable camera at mixed frame rates\n";
        roadCrossings();
        std::cout<<"PASS speed breakers block walking and sprinting, ground-only jumps cross and land\n";
        nationalCampaign();
        std::cout<<"PASS two full 24-attraction rotations, smooth patrols, duplicate rejection and playable two-route towns\n";
        play();
        std::cout << "PASS full keyboard-driven guest route with active patrols, return gate, next "
                     "town and restart\n";
    } catch (const std::exception &e) {
        std::cerr << "FAIL " << e.what() << '\n';
        return 1;
    }
}
