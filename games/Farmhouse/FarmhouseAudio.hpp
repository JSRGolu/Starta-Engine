#pragma once
#include <filesystem>
#include <memory>
namespace farmhouse {
enum class Cue { Music, Guest, Beggar, Bishnoi, Finish, GameOver, Step, Count };
/// Scene-owned mixer. Device and asset failures leave the game playable.
class FarmhouseAudio {
    struct Mixer;
    std::unique_ptr<Mixer> mixer;
public:
    explicit FarmhouseAudio(const std::filesystem::path& directory);
    ~FarmhouseAudio();
    bool play(Cue cue);
    void stopMusic();
};
}
