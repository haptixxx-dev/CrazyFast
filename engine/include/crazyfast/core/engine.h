#pragma once

#include <string>
#include <cstdint>

namespace cf {

class IRenderer;

enum class RendererBackend {
    Sdl2D,
    Gpu,
};

class Game {
public:
    virtual ~Game() = default;
    virtual void on_init(IRenderer& renderer) {}
    virtual void on_update(float dt) {}
    virtual void on_fixed_update(float dt) {}
    virtual void on_render(IRenderer& renderer) {}
    virtual void on_shutdown() {}
};

struct EngineConfig {
    std::string title = "CrazyFast";
    int width = 1280;
    int height = 720;
    float fixed_timestep = 1.0f / 60.0f;
    bool vsync = true;
    /// Retina / fractional-scale friendly back buffer when the platform supports it.
    bool high_pixel_density = true;
    /// Caps frame rate when vsync is off (0 = uncapped). Ignored while vsync is on.
    float max_fps = 0.0f;
#if defined(CRAZYFAST_USE_GPU_BY_DEFAULT) && CRAZYFAST_USE_GPU_BY_DEFAULT
    RendererBackend renderer_backend = RendererBackend::Gpu;
#else
    RendererBackend renderer_backend = RendererBackend::Sdl2D;
#endif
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
    /// Unclamped frame delta from the last tick (seconds).
    float get_delta_time() const { return m_last_dt; }
    /// Fraction [0,1] of the current fixed step consumed (for render interpolation).
    float get_fixed_update_alpha() const { return m_fixed_alpha; }
    /// Exponential moving average frame time in milliseconds (stabilized FPS readout).
    float get_smoothed_frame_time_ms() const { return m_smoothed_frame_ms; }
    bool is_running() const { return m_running; }

private:
    EngineConfig m_config;
    bool m_running = false;
    float m_fps = 0.0f;
    float m_last_dt = 0.0f;
    float m_fixed_alpha = 0.0f;
    float m_smoothed_frame_ms = 0.0f;
};

} // namespace cf
