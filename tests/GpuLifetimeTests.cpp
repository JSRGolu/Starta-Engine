#include "TopDownGame/TopDownGame.hpp"
#include "WalkaroundGame/WalkaroundGame.hpp"
#include "render/HudOverlay.hpp"
#include "render/Renderer.hpp"
#include "scene/SceneManager.hpp"
#include <SFML/Window/Window.hpp>
#include <iostream>
#include <set>

using namespace starta;
namespace {
/// Record the actual driver names allocated by the engine while forwarding every call.
GlFunctions *driver;
std::set<GLuint> vaos, buffers, shaders, programs;
void APIENTRY arrays(GLsizei n, GLuint *ids) {
    driver->GenVertexArrays(n, ids);
    vaos.insert(ids, ids + n);
}
void APIENTRY storage(GLsizei n, GLuint *ids) {
    driver->GenBuffers(n, ids);
    buffers.insert(ids, ids + n);
}
GLuint APIENTRY shader(GLenum type) {
    auto id = driver->CreateShader(type);
    shaders.insert(id);
    return id;
}
GLuint APIENTRY program() {
    auto id = driver->CreateProgram();
    programs.insert(id);
    return id;
}
void verifyDeleted(const char *query, const std::set<GLuint> &ids) {
    auto exists = reinterpret_cast<GLboolean(APIENTRY *)(GLuint)>(sf::Context::getFunction(query));
    if (!exists || ids.empty() || ids.contains(0))
        throw std::runtime_error(query);
    for (auto id : ids)
        if (exists(id))
            throw std::runtime_error(std::string("Live name: ") + query);
}
} // namespace
int main() {
    try {
        sf::Window window(sf::VideoMode(320, 240), "Starta GPU lifetime check", sf::Style::Default,
                          sf::ContextSettings(24, 0, 0, 3, 3, sf::ContextSettings::Core));
        GlFunctions original;
        driver = &original;
        auto gl = original;
        gl.GenVertexArrays = arrays;
        gl.GenBuffers = storage;
        gl.CreateProgram = program;
        gl.CreateShader = shader;
        WorldState world;
        TemporalEngine time;
        {
            Renderer renderer(gl);
            HudOverlay hud(gl);
            renderer.observe(world);
            hud.observe(world, time);
            auto mesh = ChunkMesher::sphere();
            ChunkData tile;
            for (int cycle = 0; cycle < 6; ++cycle) {
                for (int x = -4; x <= 4; ++x) {
                    tile.coord = {x, cycle};
                    world.publish(tile, &mesh);
                }
                renderer.render(Camera{}, {}, 320, 240, 2, false);
                hud.draw(320, 240, Camera{}, 60, false, false, "Grassland", SeedEditor{});
                world.regenerate({});
                renderer.cleanup(2); // Leave pending releases for the destructor.
            }
            bool rejected = false;
            try {
                ShaderProgram bad(gl, "invalid shader", "invalid shader");
            } catch (const std::runtime_error &) {
                rejected = true;
            }
            if (!rejected)
                throw std::runtime_error("Invalid shader compiled");
        }
        SceneManager scenes;
        scenes.add("WORLD", [] { return std::make_unique<games::WalkaroundGame>(); });
        scenes.add("ARENA", [] { return std::make_unique<games::TopDownGame>(); });
        for (int i = 0; i < 4; ++i) {
            scenes.load(i % 2);
            Renderer renderer(gl);
            auto &scene = scenes.scene();
            renderer.observe(scene.terrain);
            for (auto &c : scene.terrain.residents())
                renderer.upload(c.coord, scene.procedural->mesh(c));
            scene.tick(1. / 60, {});
            renderer.render(scene.rig.camera, {}, 320, 240, 3, false, &scene);
            std::array<float, 320> depth{};
            glReadPixels(0, 80, 320, 1, GL_DEPTH_COMPONENT, GL_FLOAT, depth.data());
            if (std::none_of(depth.begin(), depth.end(), [](float d) { return d < 1.f; }))
                throw std::runtime_error("No visible scene geometry");
        }
        gl.UseProgram(0);
        gl.BindVertexArray(0);
        gl.BindBuffer(ArrayBuffer, 0);
        glFinish();
        verifyDeleted("glIsVertexArray", vaos);
        verifyDeleted("glIsBuffer", buffers);
        verifyDeleted("glIsShader", shaders);
        verifyDeleted("glIsProgram", programs);
        if (glGetError() != GL_NO_ERROR)
            throw std::runtime_error("OpenGL error");
        std::cout << "PASS driver queries: 0 live engine VAOs, VBOs, shaders or programs after 54 "
                     "tile uploads, four game scene loads and shutdown\n";
    } catch (const std::exception &e) {
        std::cerr << "FAIL " << e.what() << '\n';
        return 1;
    }
}
