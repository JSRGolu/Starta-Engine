#pragma once
#include <memory>
namespace starta {
struct EngineOptions {
    int radius = 3, budget = 2;
    bool smoke = false;
};
/// Owns a single session, its services and its variable-rate/fixed-step game loop.
class Engine {
    struct Session;
    std::unique_ptr<Session> session;

  public:
    explicit Engine(EngineOptions);
    ~Engine();
    int run();
};
} // namespace starta
