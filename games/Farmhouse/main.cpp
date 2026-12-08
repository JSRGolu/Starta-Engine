#include "FarmhouseGame.hpp"
#include "game/GameHost.hpp"
#include <iostream>
int main(int argc, char **argv) {
    try {
        starta::SceneManager scenes;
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
