#include "TopDownGame/TopDownGame.hpp"
#include "WalkaroundGame/WalkaroundGame.hpp"
#include "mesh/PrimitiveFactory.hpp"
#include "scene/SceneManager.hpp"
#include <iostream>
using namespace starta;
namespace {
void check(bool ok, const char *message) {
    if (!ok)
        throw std::runtime_error(message);
}
struct Blank final : Scene {
    void build() override {}
};
struct Counts {
    int start = 0, update = 0, fixed = 0, trigger = 0, collision = 0, alive = 0;
};
class Probe final : public Behavior {
    Counts &n;

  public:
    explicit Probe(Counts &c) : n(c) { ++n.alive; }
    ~Probe() { --n.alive; }
    void onStart() override { ++n.start; }
    void onUpdate(double) override { ++n.update; }
    void onFixedUpdate(double) override { ++n.fixed; }
    void onTriggerEnter(Entity *) override { ++n.trigger; }
    void onCollisionEnter(Entity *) override { ++n.collision; }
};
Entity &named(Scene &s, const std::string &name) {
    for (auto &e : s.entities())
        if (e->active() && e->name == name)
            return *e;
    throw std::runtime_error("Missing entity " + name);
}
class SpawnDuringTick final : public Behavior {
    Counts &counts;
    bool spawned = false;

  public:
    explicit SpawnDuringTick(Counts &c) : counts(c) {}
    void onFixedUpdate(double) override {
        if (spawned)
            return;
        spawned = true;
        auto &child = scene().spawn("CHILD");
        child.collider.emplace();
        child.attach<Probe>(counts);
    }
};
void lifecycle() {
    Counts c;
    SceneManager manager;
    manager.add("LAB", [] { return std::make_unique<Blank>(); });
    manager.load(0);
    auto &s = manager.scene();
    auto &sensor = s.spawn("SENSOR");
    sensor.collider.emplace();
    sensor.collider->isTrigger = true;
    auto &body = s.spawn("ACTOR");
    body.collider.emplace();
    body.attach<Probe>(c);
    auto &wall = s.spawn("WALL");
    wall.collider.emplace();
    for (int i = 0; i < 8; ++i)
        s.tick(1. / 60, {});
    check(c.start == 1 && c.fixed == 8 && c.update == 8 && c.collision == 1 && c.trigger == 1,
          "Lifecycle counts");
    body.transform.position.x = 5;
    s.tick(1. / 60, {});
    body.transform.position.x = 0;
    s.tick(1. / 60, {});
    check(c.trigger == 2 && c.collision == 2, "Contact re-entry");
    auto id = body.id;
    body.destroy();
    s.tick(1. / 60, {});
    check(!s.find(id) && c.alive == 0, "Deferred destruction");
    s.spawn("OWNER").attach<Probe>(c);
    manager.reset();
    check(!c.alive && manager.scene().entities().empty(), "Reset ownership");
    Counts nested;
    auto &next = manager.scene();
    next.spawn("VOLUME").collider.emplace().isTrigger = true;
    next.spawn("SPAWNER").attach<SpawnDuringTick>(nested);
    next.tick(1. / 60, {});
    next.tick(1. / 60, {});
    check(nested.start == 1 && nested.trigger == 1, "First contact of a newly spawned script");
    manager.reset();
}
void rayTests() {
    Blank s;
    for (auto shape : {Shape::Sphere, Shape::Box, Shape::Capsule}) {
        auto &target = s.spawn("TARGET", {0, 0, -4});
        target.collider = ColliderComponent{shape, {1, 1, 1}, 1, 1};
        auto hit = s.physics.raycast(s, {{}, {0, 0, -4}}, 6);
        check(hit && hit->entity == &target && std::abs(hit->distance - 3) < 1e-8 &&
                  hit->normal.z > .99,
              "Ray surface");
        check(!s.physics.raycast(s, {{}, {0, 0, -1}}, 2), "Ray range");
        check(!s.physics.raycast(s, {{}, {0, 0, -1}}, 10, &target), "Ray ignored entity");
        target.collider->isTrigger = true;
        check(!s.physics.raycast(s, {{}, {0, 0, -1}}, 8, nullptr, false), "Trigger mask");
        if (shape == Shape::Capsule) {
            hit = s.physics.raycast(s, {{0, 3, -4}, {0, -1, 0}}, 8);
            check(hit && std::abs(hit->distance - 1) < 1e-8 && hit->normal.y > .99, "Capsule cap");
        }
        target.destroy();
        s.tick(0, {});
    }
    CameraRig rig;
    rig.mode = CameraMode::TopDown;
    rig.follow({}, .1);
    auto ray = rig.screenToWorldRay(400, 300, 800, 600);
    check(length(cross(ray.direction, rig.camera.position * (-1))) < 1e-8, "Top-down center ray");
    rig.mode = CameraMode::ThirdPerson;
    rig.follow({2, 0, 0}, .1);
    check(dot(rig.camera.forward(), unit(Vec3{2, 0, 0} - rig.camera.position)) > .9999,
          "Follow target");
    check(PrimitiveFactory::createCube() == PrimitiveFactory::createCube() &&
              !PrimitiveFactory::createSphere()->empty() &&
              !PrimitiveFactory::createPlane()->empty() &&
              !PrimitiveFactory::createCylinder()->empty(),
          "Shared primitives");
}
bool label(Scene &scene, std::string value) {
    HudCanvas h;
    scene.drawHud(h);
    for (auto &i : h.items)
        if (i.label.find(value) != std::string::npos)
            return true;
    return false;
}
void play(Scene &s, bool arena) {
    auto &hero = named(s, arena ? "RUNNER" : "EXPLORER");
    GameInput input;
    input.captured = !arena;
    input.width = 800;
    input.height = 600;
    input.mouseX = 400;
    input.mouseY = 300;
    bool jumped = false, moved = false;
    auto start = hero.transform.position;
    for (int i = 0; i < 300; ++i) {
        input.movement.forward = i >= 95 && i < 135 ? 1 : 0;
        input.movement.sprint = i >= 95 && i < 135;
        input.lookX = arena ? 0 : .3;
        input.jump = i == 75;
        input.epoch = !arena && i == 190;
        s.tick(1. / 60, input);
        if (i == 135)
            moved = std::hypot(hero.transform.position.x - start.x,
                               hero.transform.position.z - start.z) > 2;
        jumped |= i >= 75 && i < 80 && hero.body->velocity.y > 3;
        check(std::isfinite(length(hero.transform.position)), "Player state not finite");
    }
    check(moved, "Sprint failed near spawn");
    check(jumped, "Jump failed from settled spawn");
    if (arena) {
        // Project the drone into the same viewport used by the renderer, then fire.
        auto &drone = named(s, "DRONE");
        auto id = drone.id;
        auto delta = drone.transform.position - s.rig.camera.position;
        auto f = s.rig.camera.forward(), r = s.rig.camera.right(), u = cross(r, f);
        input.mouseX = 400 + 300 * 1.57 * dot(delta, r) / dot(delta, f);
        input.mouseY = 300 - 300 * 1.57 * dot(delta, u) / dot(delta, f);
        input.fire = true;
        s.tick(0, input);
        check(!s.find(id), "Mouse aimed hitscan missed drone");
        input.fire = false;
    } else {
        auto floor = s.physics.raycast(s, {{0, 20, 0}, {0, -1, 0}}, 40, &hero, false);
        check(floor && !floor->entity && floor->normal.y > .8, "Streamed terrain ray");
    }
    // Deterministically exercise all pickup zones without relying on procedural pathfinding.
    for (int i = 0; i < (arena ? 4 : 5); ++i) {
        if (label(s, arena ? "ARENA CLEARED" : "ALL RELICS RECOVERED"))
            break;
        auto &item = named(s, arena ? "ORB" : "RELIC");
        hero.transform.position = item.transform.position;
        hero.body->velocity = {};
        s.tick(1. / 60, input);
    }
    check(label(s, arena ? "ARENA CLEARED" : "ALL RELICS RECOVERED"), "Win condition");
}
} // namespace
int main() {
    try {
        lifecycle();
        rayTests();
        std::cout << "PASS lifecycle, collision and trigger re-entry, reset, three ray shapes and "
                     "camera projection\n";
        SceneManager m;
        m.add("EXPLORER", [] { return std::make_unique<games::WalkaroundGame>(Seeds{}); });
        m.add("ARENA", [] { return std::make_unique<games::TopDownGame>(); });
        for (int i = 0; i < 4; ++i) {
            m.load(i % 2);
            play(m.scene(), i % 2);
            std::cout << "PASS " << m.title() << " 300 movement frames, jump, picking and win\n";
            m.reset();
            m.scene().tick(1. / 60, {});
            check(label(m.scene(), i % 2 ? "ORBS 0" : "RELICS 0"), "Restart score");
        }
        m.load(1);
        auto &arena = m.scene();
        arena.tick(1. / 60, {}); // Let moving hazards establish their initial positions.
        auto &runner = named(arena, "RUNNER");
        auto &drone = named(arena, "DRONE");
        for (int hit = 0; hit < 3; ++hit) {
            runner.transform.position = drone.transform.position;
            arena.tick(1. / 60, {});
            runner.transform.position = {0, 1, 8};
            runner.body->velocity = {};
            for (int i = 0; i < 80; ++i)
                arena.tick(1. / 60, {});
        }
        check(label(arena, "SHIELD DOWN"), "Damage and loss state");
        std::cout << "PASS arena shield damage, loss and contact cooldown\n";
        std::cout << "PASS repeated scene disposal with outstanding stream jobs\n";
    } catch (const std::exception &e) {
        std::cerr << "FAIL " << e.what() << '\n';
        return 1;
    }
}
