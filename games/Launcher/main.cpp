#include "Farmhouse/FarmhouseGame.hpp"
#include "TopDownGame/TopDownGame.hpp"
#include "WalkaroundGame/WalkaroundGame.hpp"
#include "game/GameHost.hpp"
#include <iostream>
int main(int argc, char **argv) {
    try {
        starta::SceneManager scenes;
        scenes.add("RELIC EXPLORER", [] { return std::make_unique<games::WalkaroundGame>(); });
        scenes.add("ORBIT ARENA", [] { return std::make_unique<games::TopDownGame>(); });
        farmhouse::registerGame(scenes,argv[0]);
        starta::GraphicsSettings graphics;
        graphics.antialiasing = starta::Antialiasing::Msaa4;
        graphics.debugOverlay = true;
        return starta::GameHost{graphics}.run(
            scenes, argc == 2 && std::string_view(argv[1]) == "--smoke-test");
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
