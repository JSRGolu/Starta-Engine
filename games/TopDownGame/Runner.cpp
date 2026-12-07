#include "Runner.hpp"
#include "TopDownGame.hpp"
namespace games {
void Runner::onUpdate(double) {
    auto &game = static_cast<TopDownGame &>(scene());
    if (game.finished())
        return;
    if (game.input.jump)
        motor.requestJump();
    auto &in = game.input;
    auto ray = game.rig.screenToWorldRay(in.mouseX, in.mouseY, in.width, in.height);
    auto hit = game.physics.raycast(game, ray, 100, &entity());
    if (hit) {
        auto aim = hit->point - entity().transform.position;
        entity().transform.rotation.y = std::atan2(aim.x, -aim.z);
        if (in.fire && hit->entity && hit->entity->name == "DRONE")
            hit->entity->destroy();
    }
}
void Runner::onFixedUpdate(double dt) {
    auto &g = static_cast<TopDownGame &>(scene());
    motor.step(entity(), g.finished() ? starta::Movement{} : g.input.movement, g.rig.camera.yaw,
               dt);
}
void Runner::onTriggerEnter(starta::Entity *other) {
    if (other)
        static_cast<TopDownGame &>(scene()).touch(*other);
}
} // namespace games
