#include "TopDownGame.hpp"
#include "Runner.hpp"
#include "mesh/PrimitiveFactory.hpp"
namespace games {
using namespace starta;
void TopDownGame::build() {
    auto box = [&](std::string name, Vec3 p, Vec3 half, Vec3 color) -> Entity & {
        auto &e = spawn(std::move(name), p);
        e.transform.scale = half;
        e.mesh = MeshComponent{PrimitiveFactory::createCube(), color};
        e.collider = ColliderComponent{Shape::Box, half};
        return e;
    };
    box("FLOOR", {0, -.6, 0}, {12, .6, 10}, {.22, .35, .37});
    for (double k : {-1., 1.}) {
        box("WALL", {12 * k, .8, 0}, {.35, .8, 10}, {.13, .23, .29});
        box("WALL", {0, .8, 10 * k}, {12, .8, .35}, {.13, .23, .29});
        box("DIVIDER", {4 * k, .8, 0}, {.55, .8, 4}, {.34, .55, .55});
    }
    auto &runner = spawn("RUNNER", {0, 1, 6});
    cameraTarget = runner.id;
    runner.transform.scale = {.45, .75, .58};
    runner.mesh = MeshComponent{PrimitiveFactory::createCylinder(), {.24, .94, .9}, .28f};
    runner.collider = ColliderComponent{Shape::Capsule, {}, .45, .3};
    runner.body.emplace();
    runner.attach<Runner>();
    rig.mode = CameraMode::TopDown;
    rig.follow(runner.transform.position, 0);
    for (double x : {-8., 8.})
        for (double z : {-6., 6.}) {
            auto &orb = spawn("ORB", {x, .75, z});
            orb.transform.scale = {.55, .55, .55};
            orb.mesh = MeshComponent{PrimitiveFactory::createSphere(), {.95, .79, .22}, .72f};
            orb.collider = ColliderComponent{Shape::Sphere, {}, .75, 0, true};
        }
    for (double z : {-5., 2., 5.}) {
        auto &d = box("DRONE", {0, .65, z}, {.65, .65, .65}, {1, .22, .24});
        d.collider->isTrigger = true;
    }
}
void TopDownGame::touch(Entity &e) {
    if (finished() || !e.active())
        return;
    if (e.name == "ORB") {
        e.destroy();
        ++score;
    }
    if (e.name == "DRONE" && grace <= 0) {
        --health;
        grace = 1.2;
    }
}
void TopDownGame::onUpdate(double dt) {
    if (input.cameraToggle)
        rig.mode = rig.mode == CameraMode::TopDown ? CameraMode::ThirdPerson : CameraMode::TopDown;
    if (finished())
        return;
    t += dt;
    grace -= dt;
    for (auto &e : entities())
        if (e->name == "DRONE")
            e->transform.position.x = 8 * std::sin(t * .85 + e->transform.position.z);
}
void TopDownGame::drawHud(HudCanvas &h) const {
    h.rect(18, 18, 335, 99, {.06, .12, .16});
    h.text(32, 30, "ORBIT ARENA", 2.5, {.3, 1, .88});
    h.text(32, 61, "ORBS " + std::to_string(score) + " OF 4     SHIELD " + std::to_string(health),
           1.6);
    h.bar(32, 91, 300, 5, health / 3., {.25, .88, .8});
    h.text(26, float(input.height) - 38,
           finished() ? (health ? "ARENA CLEARED   R TO REPLAY" : "SHIELD DOWN   R TO RESTART")
                      : "COLLECT GOLD ORBS   CLICK RED DRONES TO FIRE   V CAMERA",
           1.6);
}
} // namespace games
