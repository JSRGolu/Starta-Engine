#include "Explorer.hpp"
#include "WalkaroundGame.hpp"
namespace games {
void Explorer::onUpdate(double) {
    if (scene().input.jump)
        motor.requestJump();
    if (scene().input.interact) {
        auto &cam = scene().rig.camera;
        auto hit = scene().physics.raycast(scene(), {cam.position, cam.forward()}, 3.5, &entity());
        if (hit && hit->entity)
            onTriggerEnter(hit->entity);
    }
}
void Explorer::onFixedUpdate(double dt) {
    motor.step(entity(), scene().input.movement, scene().rig.camera.yaw, dt);
}
void Explorer::onTriggerEnter(starta::Entity *e) {
    if (e && e->name == "RELIC")
        static_cast<WalkaroundGame &>(scene()).collect(*e);
}
} // namespace games
