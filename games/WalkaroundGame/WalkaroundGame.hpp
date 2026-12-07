#pragma once
#include "scene/Scene.hpp"
namespace games {
class WalkaroundGame final : public starta::Scene {
    std::optional<starta::Seeds> initialSeeds;
    double elapsed = 0;
    int score = 0;

  public:
    explicit WalkaroundGame(std::optional<starta::Seeds> seeds = {}) : initialSeeds(seeds) {}
    void build() override;
    void onUpdate(double) override;
    void drawHud(starta::HudCanvas &) const override;
    void collect(starta::Entity &);
};
} // namespace games
