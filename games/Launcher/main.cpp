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
        return starta::GameHost{}.run(scenes,
                                      argc == 2 && std::string_view(argv[1]) == "--smoke-test");
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
