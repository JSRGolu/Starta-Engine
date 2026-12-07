#include "render/Renderer.hpp"
#include "scene/Scene.hpp"
namespace starta {
namespace {
constexpr auto vertex = R"(#version 330 core
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
layout(location=2) in vec3 color;
uniform vec3 offset, scale, forward, right, axisX, axisY, axisZ, tint;
uniform float emission;
uniform float aspect;
out vec3 lit;
out float depth;
void main(){
    mat3 rotation=mat3(axisX,axisY,axisZ);
    vec3 p=rotation*(position*scale)+offset,up=cross(right,forward);
    depth=dot(p,forward);
    gl_Position=vec4(dot(p,right)*1.57/aspect,dot(p,up)*1.57,1.00016*depth-.160013,depth);
    float sun=max(dot(normalize(rotation*(normal/max(abs(scale),vec3(.0001)))),normalize(vec3(-.6,.82,.35))),0.);
    lit=color*tint*(vec3(.57,.63,.68)+sun*vec3(.62,.57,.45)+emission);
})";
constexpr auto fragment = R"(#version 330 core
in vec3 lit;in float depth;
uniform float horizon;
out vec4 pixel;
void main(){float fog=smoothstep(.13*horizon,horizon,max(depth,0.));
pixel=vec4(mix(lit,vec3(.69,.77,.75),fog),1.);})";
constexpr auto skyVS = R"(#version 330 core
layout(location=0) in vec3 position;out vec2 uv;
void main(){uv=position.xy;gl_Position=vec4(uv,1.,1.);})";
constexpr auto skyFS = R"(#version 330 core
in vec2 uv;out vec4 pixel;uniform vec3 forward,right;uniform float aspect;
void main(){vec3 ray=normalize(forward+right*uv.x*aspect/1.57+cross(right,forward)*uv.y/1.57);
vec3 sky=mix(vec3(.69,.77,.75),vec3(.32,.55,.67),smoothstep(0.,.78,ray.y));
float glow=pow(max(dot(ray,normalize(vec3(-.6,.82,.35))),0.),42.);
pixel=vec4(sky+vec3(.33,.22,.09)*glow,1.);})";
} // namespace
Renderer::Renderer(GlFunctions &api)
    : gl(api), scene(api, vertex, fragment), sky(api, skyVS, skyFS), sphere(api), box(api),
      skyTriangle(api) {
    sphere.upload(ChunkMesher::sphere());
    Mesh cube;
    ChunkMesher::box(cube, {{}, {1, 1, 1}}, {.86, .48, .2});
    box.upload(cube);
    skyTriangle.upload({{-1, -1, 0, 0, 0, 0, 0, 0, 0},
                        {3, -1, 0, 0, 0, 0, 0, 0, 0},
                        {-1, 3, 0, 0, 0, 0, 0, 0, 0}});
}
void Renderer::observe(WorldState &world) {
    connections.push_back(world.loaded.observe([this](const OnChunkLoaded &e) {
        if (e.chunk.dirtyMesh && e.mesh) {
            upload(e.chunk.coord, *e.mesh);
        }
    }));
    connections.push_back(world.unloaded.observe([this](const OnChunkUnloaded &e) {
        auto node = tiles.extract(e.coord);
        if (!node.empty()) {
            // Transfer ownership of this exact generation; a reload at the same key stays alive.
            if (retirements.size() == EventQueue::Capacity)
                retirements.dispatch(1);
            auto retired = std::make_shared<decltype(node)>(std::move(node));
            retirements.post([retired] {});
        }
    }));
}
void Renderer::upload(Coord c, const Mesh &mesh) {
    tiles.try_emplace(c, gl).first->second.upload(mesh);
}
void Renderer::release(Coord c) { tiles.erase(c); }
void Renderer::render(const Camera &cam, std::span<const RigidBody> bodies, unsigned width,
                      unsigned height, int radius, bool wire, const Scene *entities) {
    glViewport(0, 0, width, height);
    glClear(GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);
    auto view = [&](ShaderProgram &p) {
        p.use();
        p.uniform("forward", cam.forward());
        p.uniform("right", cam.right());
        p.uniform("aspect", float(width) / std::max(1u, height));
    };
    view(sky);
    skyTriangle.draw();
    glEnable(GL_DEPTH_TEST);
    view(scene);
    scene.uniform("axisX", {1, 0, 0});
    scene.uniform("axisY", {0, 1, 0});
    scene.uniform("axisZ", {0, 0, 1});
    scene.uniform("tint", {1, 1, 1});
    scene.uniform("emission", 0.f);
    scene.uniform("scale", Vec3{1, 1, 1});
    scene.uniform("horizon", float(radius * Side));
    if (wire) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    }
    for (auto &[coord, mesh] : tiles) {
        // Subtract in double before uploading floats, preserving nearby geometry far from spawn.
        scene.uniform("offset", origin(coord) - cam.position);
        mesh.draw();
    }
    for (size_t i = 1; i < bodies.size(); ++i) {
        auto &b = bodies[i];
        scene.uniform("offset", b.position - cam.position);
        scene.uniform("scale", b.extent());
        (b.shape == Shape::Box ? box : sphere).draw();
    }
    if (entities) {
        std::erase_if(assets, [](const auto &entry) { return entry.first.use_count() == 1; });
        for (auto &e : entities->entities()) {
            if (!e->active() || !e->mesh || !e->mesh->visible || !e->mesh->asset)
                continue;
            const auto &m = *e->mesh;
            const auto &tr = e->transform;
            auto [it, fresh] = assets.try_emplace(m.asset, gl);
            if (fresh)
                it->second.upload(*m.asset);
            auto r = tr.right(), f = tr.forward();
            scene.uniform("axisX", r);
            scene.uniform("axisY", cross(r, f));
            scene.uniform("axisZ", f * (-1));
            scene.uniform("offset", tr.position - cam.position);
            scene.uniform("scale", tr.scale);
            scene.uniform("tint", m.tint);
            scene.uniform("emission", m.emission);
            it->second.draw();
        }
    }
    if (wire) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }
}
} // namespace starta
