#pragma once
#include "game/CharacterMotor.hpp"
namespace games {
class Explorer final : public starta::Behavior {
    starta::CharacterMotor motor;

  public:
    void onUpdate(double) override;
    void onFixedUpdate(double) override;
    void onTriggerEnter(starta::Entity *) override;
};
} // namespace games
