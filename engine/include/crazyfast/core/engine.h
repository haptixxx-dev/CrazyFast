#pragma once

#include <string>
#include <cstdint>

namespace cf {

class Renderer;

class Game {
public:
    virtual ~Game() = default;
    virtual void on_init(Renderer& renderer) {}
    virtual void on_update(float dt) {}
    virtual void on_fixed_update(float dt) {}
    virtual void on_render(Renderer& renderer) {}
    virtual void on_shutdown() {}
};

struct EngineConfig {
    std::string title = "CrazyFast";
    int width = 1280;
    int height = 720;
    float fixed_timestep = 1.0f / 60.0f;
    bool vsync = true;
};

class Engine {
public:
    Engine(const std::string& title, int width, int height);
    explicit Engine(const EngineConfig& config);
    ~Engine();

    Engine(const Engine&) = delete;
    Engine& operator=(const Engine&) = delete;

    void run(Game& game);
    void quit();

    float get_fps() const { return m_fps; }
    bool is_running() const { return m_running; }

private:
    EngineConfig m_config;
    bool m_running = false;
    float m_fps = 0.0f;
};

} // namespace cf
