#include "Engine.hpp"
#include "core/FixedClock.hpp"
#include "core/ServiceLocator.hpp"
#include "input/InputHandler.hpp"
#include "player/FirstPersonController.hpp"
#include "pcg/BiomeGenerator.hpp"
#include "pcg/BiomeType.hpp"
#include "render/HudOverlay.hpp"
#include "render/Renderer.hpp"
#include "world/ChunkStreamer.hpp"
#include <iostream>
namespace starta {
struct Engine::Session final : CommandReceiver {
    EngineOptions options;
    sf::Window window;
    GlFunctions gl;
    WorldState world;
    TemporalEngine time;
    Renderer renderer;
    HudOverlay hud;
    PhysicsEngine physics;
    ChunkStreamer streamer;
    FirstPersonController player;
    InputHandler input;
    SeedEditor editor;
    ServiceLocator services;
    EventQueue changes;
    FixedClock simulation;
    bool awaitingSpawn = true, wire = false;
    unsigned smokeStage = 0;
    Seeds smokeSeeds;
    int fps = 0, frames = 0;
    double elapsed = 0;
    explicit Session(EngineOptions opt)
        : options(opt), window(sf::VideoMode(1180, 740), "Starta Engine", sf::Style::Default,
                               sf::ContextSettings(24, 0, 0, 3, 3, sf::ContextSettings::Core)),
          renderer(gl), hud(gl), physics(world), streamer(world, time, opt.radius, opt.budget),
          player(physics, world), input(window) {
        auto actual = window.getSettings();
        if (!window.isOpen() || actual.majorVersion * 10 + actual.minorVersion < 33 ||
            !(actual.attributeFlags & sf::ContextSettings::Core)) {
            throw std::runtime_error("OpenGL 3.3 Core or newer is required");
        }
        window.setVerticalSyncEnabled(!opt.smoke);
        window.setKeyRepeatEnabled(false);
        services.provide(world.router);
        services.provide(physics);
        services.provide(renderer);
        renderer.observe(world);
        hud.observe(world, time);
        player.camera.position = {0, 6.8, 0};
    }
    void move(Movement m) override {
        player.move(m);
    }
    void look(double x, double y) override {
        player.camera.look(x, y);
    }
    void jump() override {
        if (!awaitingSpawn) {
            player.jump();
        }
    }
    void toggleFly() override {
        if (!awaitingSpawn) {
            player.toggleFly();
        }
    }
    void toggleWire() override {
        wire = !wire;
    }
    void makeCommandRoom() {
        if (changes.size() == EventQueue::Capacity) changes.dispatch(1);
    }
    void cycleEpoch() override {
        makeCommandRoom();
        changes.post([this] { time.next(); });
    }
    void applySeeds(Seeds seeds) override {
        makeCommandRoom();
        changes.post([this, seeds] {
            world.regenerate(seeds);
            simulation.reset();
            awaitingSpawn = true;
            player.camera.position = {0, 6.8, 0};
        });
    }
    void regenerateSeeds() override {
        auto next = services.get<SeedRouter>().seeds();
        next.randomize();
        applySeeds(next);
    }
    void spawnBody() override {
        if (awaitingSpawn) {
            return;
        }
        RigidBody b;
        b.shape = Shape::Box;
        b.position = player.camera.position + player.camera.forward() * 2;
        b.velocity = player.camera.forward() * 7;
        services.get<PhysicsEngine>().spawn(b);
    }
    void update(double dt) {
        changes.dispatch(8);
        if (!awaitingSpawn) {
            player.update(std::min(dt, .2));
        }
        streamer.setFocus(player.camera.position);
        streamer.update(dt);
        renderer.cleanup(options.budget * 2);
        // The spawn capsule straddles four tiles, including the two negative axes.
        if (awaitingSpawn && world.find({0, 0}) && world.find({-1, 0}) &&
            world.find({0, -1}) && world.find({-1, -1})) {
            player.spawn();
            awaitingSpawn = false;
        }
        if (awaitingSpawn) {
            return;
        }
        physics.update(dt);
        simulation.advance(dt, [&](double fixedDt) {
            player.fixedUpdate(fixedDt);
            physics.fixedUpdate(fixedDt);
            player.afterPhysics();
        });
    }
    void draw(sf::Vector2u size) {
        services.get<Renderer>().render(player.camera, physics.bodies(), size.x, size.y,
                                        options.radius, wire);
        auto climate = BiomeGenerator(world.router.seeds())
                           .at(player.camera.position.x, player.camera.position.z);
        auto index = std::max_element(climate.begin(), climate.end()) - climate.begin();
        hud.draw(size.x, size.y, player.camera, fps, input.captured(), player.flying(),
                 biomeTypes()[index].name, editor);
    }
    bool smokeComplete(sf::Vector2u size) {
        if (!options.smoke || renderer.resident() < 9 || awaitingSpawn) {
            return false;
        }
        if (smokeStage == 0) {
            SpawnBodyCommand{}.execute(*this);
            if (physics.bodies().size() != 2 || physics.bodies().back().shape != Shape::Box) {
                throw std::runtime_error("Box command failed");
            }
            ToggleFlyCommand{}.execute(*this);
            if (!player.flying()) {
                throw std::runtime_error("Fly command failed");
            }
            ToggleFlyCommand{}.execute(*this);
            CycleEpochCommand{}.execute(*this);
            ++smokeStage;
            return false;
        }
        if (smokeStage == 1) {
            if (time.epoch() != 1 || world.find({0, 0})->epoch != 1) {
                return false;
            }
            smokeSeeds = world.router.seeds();
            RegenerateSeedsCommand{}.execute(*this);
            ++smokeStage;
            return false;
        }
        if (world.router.seeds() == smokeSeeds || physics.bodies().size() != 1) {
            throw std::runtime_error("Seed reset failed");
        }
        auto pos = physics.bodies().front().position;
        if (std::hypot(pos.x, pos.z) > .01 || pos.y < world.find({0, 0})->height(0, 0)) {
            throw std::runtime_error("Unsafe respawn");
        }
        std::array<float, 64> depth{};
        glReadPixels(size.x / 2 - 32, size.y / 4, 64, 1, GL_DEPTH_COMPONENT, GL_FLOAT,
                     depth.data());
        if (std::none_of(depth.begin(), depth.end(), [](float d) { return d < 1.f; }) ||
            glGetError() != GL_NO_ERROR) {
            throw std::runtime_error("Invalid rendered world depth");
        }
        std::cout << "OpenGL " << glGetString(GL_VERSION) << ", " << renderer.resident()
                  << " GPU tiles, box/flight/epoch/regeneration and framebuffer OK\n";
        return true;
    }
};
Engine::Engine(EngineOptions opts) : session(std::make_unique<Session>(opts)) {}
Engine::~Engine() = default;
int Engine::run() {
    auto &s = *session;
    sf::Clock clock, uptime;
    while (s.input.poll(s, s.editor, s.world.router.seeds())) {
        double dt = clock.restart().asSeconds();
        s.update(dt);
        auto size = s.window.getSize();
        if (!size.x || !size.y) {
            sf::sleep(sf::milliseconds(16));
            continue;
        }
        s.draw(size);
        bool done = s.smokeComplete(size);
        s.window.display();
        if (done) {
            break;
        }
        if (s.options.smoke && uptime.getElapsedTime().asSeconds() > 20) {
            throw std::runtime_error("Smoke test timed out");
        }
        s.elapsed += dt;
        ++s.frames;
        if (s.elapsed >= .5) {
            s.fps = int(s.frames / s.elapsed + .5);
            s.frames = 0;
            s.elapsed = 0;
        }
    }
    return 0;
}
} // namespace starta
