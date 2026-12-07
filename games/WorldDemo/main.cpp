#include "Engine.hpp"
#include <iostream>
#include <string>
#include <string_view>
#include <stdexcept>
int main(int argc, char **argv) {
    try {
        starta::EngineOptions options;
        for (int i = 1; i < argc; ++i) {
            std::string_view arg = argv[i];
            if (arg == "--smoke-test") {
                options.smoke = true;
                continue;
            }
            if ((arg != "--distance" && arg != "--budget") || i + 1 >= argc) {
                throw std::runtime_error(
                    "Usage: StartaEngine [--distance 1..16] [--budget 1..8] [--smoke-test]");
            }
            std::string value = argv[++i];
            std::size_t end;
            int n = std::stoi(value, &end);
            if (end != value.size() || n < 1 || n > (arg == "--distance" ? 16 : 8)) {
                throw std::runtime_error("Invalid streaming limit");
            }
            (arg == "--distance" ? options.radius : options.budget) = n;
        }
        return starta::Engine(options).run();
    } catch (const std::exception &e) {
        std::cerr << "Starta: " << e.what() << '\n';
        return 1;
    }
}
