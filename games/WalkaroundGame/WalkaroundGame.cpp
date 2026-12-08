#include "WalkaroundGame.hpp"
#include "Explorer.hpp"
#include "mesh/PrimitiveFactory.hpp"
namespace games {
using namespace starta;
void WalkaroundGame::build() {
    Seeds seeds = initialSeeds.value_or(Seeds{});
    if (!initialSeeds)
        seeds.randomize();
    enableWorld(seeds);
    auto ground = [&](double x, double z) {
        auto c = locate(x, z);
        auto p = origin(c);
        return terrain.find(c)->height(x - p.x, z - p.z);
    };
    auto &hero = spawn("EXPLORER", {0, ground(0, 0) + 1.1, 0});
    cameraTarget = hero.id;
    hero.collider = ColliderComponent{Shape::Capsule, {}, .35, .55};
    hero.body.emplace();
    hero.attach<Explorer>();
    rig.camera.yaw = 0;
    rig.camera.pitch = 0;
    rig.follow(hero.transform.position, 0);
    auto relicMat = MaterialAsset::metal({1.0, .78, .22}, .16f);
    auto crateMat = MaterialAsset::dirtRoad({.64, .38, .22});
    for (Vec3 p : {Vec3{0, 0, -3}, {-4, 0, -7}, {3, 0, -10}, {8, 0, -6}, {9, 0, 1}}) {
        auto surface = physics.raycast(*this, {{p.x, Bottom + Levels * Step + 8., p.z}, {0, -1, 0}},
                                       Levels * Step + 16., &hero, false);
        p.y = (surface ? surface->point.y : ground(p.x, p.z)) + 1;
        auto &relic = spawn("RELIC", p);
        relic.transform.scale = {.35, .65, .35};
        relic.mesh = MeshComponent{PrimitiveFactory::createCylinder(), {1, 1, 1}, 1.4f};
        relic.mesh->material = relicMat;
        relic.collider = ColliderComponent{Shape::Sphere, {}, .8, 0, true};
    }
    for (double x : {-2., 2., 5.}) {
        auto &crate = spawn("CRATE", {x, ground(x, -4) + .7, -4});
        crate.transform.scale = {.6, .6, .6};
        crate.mesh = MeshComponent{PrimitiveFactory::createCube()};
        crate.mesh->material = crateMat;
        crate.collider = ColliderComponent{Shape::Box, {.6, .6, .6}};
        crate.body.emplace();
    }
    lighting.shadowCascades = 2;
    lighting.shadowNearRange = 14.f;
    lighting.shadowRange = 64.f;
    lighting.post.bloom = true;
    lighting.post.bloomThreshold = 1.15f;
    lighting.post.bloomIntensity = .28f;
}
void WalkaroundGame::collect(Entity &e) {
    if (e.active()) {
        e.destroy();
        ++score;
    }
}
void WalkaroundGame::onUpdate(double dt) {
    if (score < 5)
        elapsed += dt;
    if (input.epoch)
        procedural->nextEpoch();
    rig.camera.look(input.lookX, input.lookY);
    for (auto &e : entities())
        if (e->name == "RELIC")
            e->transform.rotation.y += dt;
}
void WalkaroundGame::drawHud(HudCanvas &h) const {
    h.rect(18, 18, 370, 101, {.07, .12, .12});
    h.text(32, 30, "RELIC EXPLORER", 2.5, {1, .8, .35});
    h.text(32, 60,
           "RELICS " + std::to_string(score) + " OF 5     TIME " + std::to_string(int(elapsed)),
           1.6);
    h.bar(32, 91, 330, 5, score / 5., {1, .73, .22});
    h.text(26, float(input.height) - 37,
           score == 5       ? "ALL RELICS RECOVERED   R TO REPLAY"
           : input.captured ? "WASD MOVE   SHIFT RUN   SPACE JUMP   E REACH   T EPOCH"
                            : "CLICK TO EXPLORE   COLLECT THE FIVE GOLD RELICS",
           1.6);
    if (input.captured)
        h.crosshair(input.width * .5, input.height * .5);
}
} // namespace games
