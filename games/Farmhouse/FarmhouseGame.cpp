#include "FarmhouseGame.hpp"
#include "VillageArt.hpp"
#include "mesh/PrimitiveFactory.hpp"
namespace farmhouse {
using namespace starta;
void registerGame(SceneManager &manager,const std::filesystem::path& executable) {
    auto campaign = std::make_shared<Campaign>(Campaign{std::random_device{}(), 1});
    auto base=std::filesystem::weakly_canonical(executable).parent_path();
    auto directory=base/"FarmhouseAudio";
    if(base.filename()=="MacOS") directory=base.parent_path()/"Resources"/"FarmhouseAudio";
    manager.add("BHAI KA FARMHOUSE",
                [campaign,directory] { return std::make_unique<FarmhouseGame>(campaign,std::make_unique<FarmhouseAudio>(directory)); });
}
void FarmhouseGame::begin() {
    for (auto &e : entities())
        e->destroy();
    round = upcoming.valid()?upcoming.get():buildPlayable(campaign->seed,campaign->level,stop.get_token(),campaign->previousRoads);
    auto history=campaign->previousRoads;
    history.push_back(round->town.roadFingerprint());
    if(history.size()>8)history.erase(history.begin());
    upcoming=std::async(std::launch::async,buildPlayable,campaign->seed,campaign->level+1,stop.get_token(),history);
    celebration = 0;
    if(audio) audio->play(Cue::Music);
    auto art = [&](std::string name, Vec3 p, MeshAsset mesh) -> Entity * {
        auto &e = spawn(std::move(name), p);
        e.mesh = MeshComponent{mesh};
        return &e;
    };
    art("NEIGHBOURHOOD", {}, villageMesh(round->town, campaign->seed));
    hero.emplace(*this,makeFigure(Figure::Bhai),Figure::Bhai,round->hero.location,0);
    women.clear();
    for (int i=0;i<3;++i)
        women.emplace_back(*this,makeFigure(Figure::Guest,i),Figure::Guest,position(round->town.guests[i]),i*2.1);
    hazards.clear();
    auto regular=makeFigure(Figure::Pursuer), special=makeFigure(Figure::Bishnoi);
    for(auto& h:round->pursuers)
        hazards.emplace_back(*this,h.crossCountry?special:regular,h.crossCountry?Figure::Bishnoi:Figure::Pursuer,
                             h.location,hazards.size()*.71);
    entrance = art("COURTYARD", position(round->town.home) + Vec3{0, .115, 0},
                   PrimitiveFactory::createCylinder());
    entrance->transform.scale = {.8, .016, .8};
    entrance->mesh->tint = {.93, .60, .24};
    cameraTarget = 0; // This overhead view translates rigidly with the continuous player position.
    lighting.shadowCascades = 1;
    lighting.shadowRange = 36.f;
    lighting.post.bloom = true;
    lighting.post.bloomThreshold = 1.15f;
    lighting.post.bloomIntensity = .26f;
    lighting.post.ambientOcclusion = true;
    lighting.post.aoIntensity = .48f;
    rig = CameraRig{};
    rig.mode = CameraMode::TopDown;
    rig.overheadOffset = {0,16,10};
    rig.follow(round->hero.location, 0);
}
void FarmhouseGame::onUpdate(double dt) {
    if (round->won && (celebration += dt) > 2.5) {
        if(upcoming.wait_for(std::chrono::seconds(0))!=std::future_status::ready)return;
        campaign->previousRoads.push_back(round->town.roadFingerprint());
        if(campaign->previousRoads.size()>8)campaign->previousRoads.erase(campaign->previousRoads.begin());
        ++campaign->level;
        begin();
        return;
    }
    Tile direction{};
    if (input.movement.right)
        direction.x = input.movement.right > 0 ? 1 : -1;
    if (input.movement.forward)
        direction.z = input.movement.forward > 0 ? 1 : -1;
    bool wasGrounded=round->grounded();
    auto lives=round->lives;
    auto invited=round->invited;
    bool alreadyWon=round->won;
    round->tick(dt, direction, input.movement.sprint,input.jump);
    bool caught=lives!=round->lives;
    bool footfall=hero->pose(round->hero.location,dt,caught);
    if((footfall || !wasGrounded) && !caught && round->grounded() && audio) audio->play(Cue::Step);
    rig.camera.position=Vec3{round->hero.location.x,0,round->hero.location.z}+rig.overheadOffset;
    for(size_t i=0;i<women.size();++i) {
        women[i].show(!round->invited[i]);
        if(!round->invited[i]) women[i].pose(position(round->town.guests[i]),dt);
        else if(!invited[i] && audio) audio->play(Cue::Guest);
    }
    for(size_t i=0;i<hazards.size();++i)
        hazards[i].pose(round->pursuers[i].location,dt);
    if(caught && audio) {
        audio->play(round->caughtByBishnoi?Cue::Bishnoi:Cue::Beggar);
        if(!round->lives) { audio->stopMusic(); audio->play(Cue::GameOver); }
    }
    if(!alreadyWon && round->won && audio) {
        audio->stopMusic(); audio->play(Cue::Finish);
    }
    if (round->count() == 3) {
        entrance->mesh->tint = {.13, .91, .67};
        entrance->mesh->emission = 1.8f;
    }
}
void FarmhouseGame::drawHud(HudCanvas &h) const {
    auto &r = *round;
    auto &t = r.town;
    Vec3 ink{.99, .92, .76}, gold{1, .70, .28}, mint{.30, .96, .78}, dark{.095, .14, .15};
    h.rect(16, 16, 298, 80, dark);
    h.rect(16, 16, 4, 80, gold);
    h.text(30, 27, "BHAI KA FARMHOUSE", 2.25, gold);
    h.text(30, 55,
           "GUESTS " + std::to_string(r.count()) + " OF 3    LIVES " + std::to_string(r.lives),
           1.55, ink);
    h.text(30, 76, "NEIGHBOURHOOD " + std::to_string(campaign->level)+"    BEGGARS "+std::to_string(campaign->level+3), 1.15, mint);
    h.rect(16,98,298,63,dark);
    for(int i=0;i<3;++i){
        const auto& place=catalogue[t.attractions[i]];
        h.text(28,105+18*i,std::to_string(i+1)+" "+place.name+"  "+place.region,1.12,r.invited[i]?mint:gold);
    }
    if (input.width > 520) {
        float unit=std::min({4.f, (input.width*.32f)/t.width, (input.height*.4f)/t.height});
        float x = float(input.width) - unit * t.width - 24, y = 32;
        h.rect(x - 8, y - 8, t.width * unit + 16, t.height * unit + 16, dark);
        auto mark = [&](Tile p, Vec3 color, float size) {
            h.rect(x + p.x * unit - size / 2 + 2, y + (t.height - 1 - p.z) * unit - size / 2 + 2,
                   size, size, color);
        };
        for (int z = 0; z < t.height; ++z)
            for (int col = 0; col < t.width; ++col) {
                Tile p{col, z};
                if (t.at(p) != Ground::Water)
                    mark(p, t.street(p) ? Vec3{.53, .53, .42} : Vec3{.25, .37, .27}, unit);
            }
        mark(t.home, mint, 7);
        for (int i = 0; i < 3; ++i)
            if (!r.invited[i])
                {mark(t.guests[i], gold, 10);h.text(x+unit*t.guests[i].x,y+unit*(t.height-1-t.guests[i].z)-2,std::to_string(i+1),1,dark);}
        h.rect(x + r.hero.location.x / 2.8 * unit - .5,
               y + (t.height-1+r.hero.location.z / 2.8) * unit - .5,5,5,{1,1,1});
    }
    std::string hint = "FIND GUESTS   SPACE TO JUMP STRIPED BUMPS";
    if (!r.lives)
        hint = "OUT OF LIVES   R TO RETRY THIS TOWN";
    else if (r.won)
        hint = "EVERYONE IS HOME   NEXT NEIGHBOURHOOD";
    else if (r.count() == 3)
        hint = "RETURN TO THE FARMHOUSE   MINT ON MAP";
    float y = std::max(100.f, float(input.height) - 62);
    h.rect(16, y, 412, 31, dark);
    h.text(27, y + 9, hint, 1.5, r.count() == 3 ? mint : ink);
}
} // namespace farmhouse
