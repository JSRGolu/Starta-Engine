#pragma once
#include "scene/Scene.hpp"
namespace games {
class TopDownGame final : public starta::Scene {
    int score = 0, health = 3;
    double grace = 0, t = 0;

  public:
    void build() override;
    void onUpdate(double) override;
    void drawHud(starta::HudCanvas &) const override;
    bool finished() const { return score == 4 || health == 0; }
    void touch(starta::Entity &);
};
} // namespace games
