#pragma once
#include "scene/Scene.hpp"
namespace farmhouse {
enum class Figure { Bhai, Guest, Pursuer, Bishnoi };
/// Six reusable meshes with vertices relative to the neck, shoulders and hips.
struct FigureParts {
    starta::MeshAsset torso, head, arm, leg;
};
FigureParts makeFigure(Figure kind, int outfit = 0);
class CharacterRig {
    starta::Entity *torso, *head;
    std::array<starta::Entity*,2> arms, legs;
    starta::Vec3 previous;
    Figure kind;
    double yaw, phase, idleTime, blend = 0;
public:
    CharacterRig(starta::Scene&, const FigureParts&, Figure, starta::Vec3, double seedPhase);
    /// Returns true on a moving foot contact. Teleports reset motion without a stride.
    bool pose(starta::Vec3 location, double dt, bool teleport = false);
    void show(bool visible);
};
}
