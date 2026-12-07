#pragma once
#include "core/EventQueue.hpp"
#include "mesh/ChunkMesher.hpp"
#include "physics/RigidBody.hpp"
#include "render/Camera.hpp"
#include "render/GpuMesh.hpp"
#include "render/ShaderProgram.hpp"
#include "scene/MeshComponent.hpp"
#include <map>
namespace starta {
/// Manages streamed geometry on the context thread and draws camera-relative frames.
class Scene;
class Renderer {
    EventQueue retirements;
    std::vector<Subscription> connections;
    GlFunctions &gl;
    ShaderProgram scene, sky;
    GpuMesh sphere, box, skyTriangle;
    std::map<MeshAsset, GpuMesh, std::owner_less<MeshAsset>> assets;
    std::unordered_map<Coord, GpuMesh, CoordHash> tiles;

  public:
    explicit Renderer(GlFunctions &);
    void observe(WorldState &);
    void cleanup(std::size_t budget) { retirements.dispatch(budget); }
    void upload(Coord, const Mesh &);
    void release(Coord);
    void render(const Camera &, std::span<const RigidBody>, unsigned width, unsigned height,
                int radius, bool wire, const Scene *entities = nullptr);
    size_t resident() const { return tiles.size(); }
};
} // namespace starta
