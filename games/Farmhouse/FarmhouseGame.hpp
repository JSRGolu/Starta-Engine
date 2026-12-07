#pragma once
#include "LevelBuilder.hpp"
#include <future>
#include "CharacterRig.hpp"
#include "FarmhouseAudio.hpp"
#include "scene/Scene.hpp"
#include "scene/SceneManager.hpp"
namespace farmhouse {
struct Campaign {
    unsigned seed;
    std::uint64_t level = 1;
    std::vector<std::uint64_t> previousRoads;
};
class FarmhouseGame final : public starta::Scene {
    std::shared_ptr<Campaign> campaign;
    std::unique_ptr<Round> round;
    std::optional<CharacterRig> hero;
    std::vector<CharacterRig> women, hazards;
    std::unique_ptr<FarmhouseAudio> audio;
    starta::Entity *entrance = nullptr;
    double celebration = 0;
    std::stop_source stop;
    std::future<std::unique_ptr<Round>> upcoming;
    void begin();

  public:
    explicit FarmhouseGame(std::shared_ptr<Campaign> progress,
                          std::unique_ptr<FarmhouseAudio> sound = {})
        : campaign(std::move(progress)), audio(std::move(sound)) {}
    ~FarmhouseGame() override {stop.request_stop();}
    void build() override { begin(); }
    void onUpdate(double) override;
    void drawHud(starta::HudCanvas &) const override;
    const Round &state() const { return *round; }
};
void registerGame(starta::SceneManager &, const std::filesystem::path& executable);
} // namespace farmhouse
