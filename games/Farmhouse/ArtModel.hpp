#pragma once
#include "VillageArt.hpp"
#include "mesh/ChunkMesher.hpp"
namespace farmhouse {
using starta::Vec3;using starta::Mesh;using starta::MeshAsset;using starta::ChunkMesher;using starta::pi;
struct Model {
    Mesh mesh;
    void box(Vec3 p, Vec3 half, Vec3 color) { ChunkMesher::box(mesh, {p, half}, color); }
    // Closed tapered facets for tiled roofs, canopies and clothing.
    void frustum(Vec3 p, double low, double high, double height, int sides, Vec3 color,
                 double angle = 0) {
        auto rim = [&](int i, double r, double y) {
            double a = angle + 2 * pi * i / sides;
            return p + Vec3{r * std::cos(a), y, r * std::sin(a)};
        };
        for (int i = 0; i < sides; ++i) {
            auto a = rim(i, low, 0), b = rim(i + 1, low, 0), c = rim(i + 1, high, height),
                 d = rim(i, high, height);
            auto normal = (a + b) * .5 - p;
            triangle(mesh, a, b, c, color, normal);
            triangle(mesh, a, c, d, color, normal);
            triangle(mesh, p + Vec3{0, height, 0}, c, d, color, {0, 1, 0});
        }
    }
    MeshAsset finish() { return std::make_shared<Mesh>(std::move(mesh)); }
};
void buildLandmark(Model&,Tile,unsigned);
}
