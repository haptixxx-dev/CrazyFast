#include <crazyfast/core/engine.h>
#include <crazyfast/core/window.h>
#include <crazyfast/core/time.h>
#include <crazyfast/core/input.h>
#include <crazyfast/graphics/irenderer.h>
#include <crazyfast/graphics/sdl_renderer.h>
#include <crazyfast/graphics/gpu_renderer.h>
#include <SDL3/SDL.h>

#include <algorithm>
#include <memory>

namespace cf {

namespace {

std::unique_ptr<IRenderer> make_renderer(SDL_Window* window, const EngineConfig& config) {
    if (config.renderer_backend == RendererBackend::Gpu) {
        auto gpu = std::make_unique<GpuRenderer>(window, config.vsync);
        if (gpu->is_valid()) {
            return gpu;
        }
        SDL_Log("GPU renderer failed to initialize, falling back to SDL_Renderer: %s",
                SDL_GetError());
    }
    return std::make_unique<SdlRenderer>(window, config.vsync);
}

} // namespace

Engine::Engine(const std::string& title, int width, int height) {
    m_config.title = title;
    m_config.width = width;
    m_config.height = height;
}

Engine::Engine(const EngineConfig& config) : m_config(config) {}

Engine::~Engine() = default;

void Engine::run(Game& game) {
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMEPAD)) {
        SDL_Log("Failed to init SDL: %s", SDL_GetError());
        return;
    }

    Uint64 window_flags = SDL_WINDOW_RESIZABLE;
    if (m_config.high_pixel_density) {
        window_flags |= SDL_WINDOW_HIGH_PIXEL_DENSITY;
    }

    Window window(m_config.title, m_config.width, m_config.height, window_flags);
    if (!window.is_valid()) {
        SDL_Quit();
        return;
    }

    auto renderer = make_renderer(window.get_handle(), m_config);
    if (!renderer || !renderer->is_valid()) {
        SDL_Log("Failed to create renderer");
        SDL_Quit();
        return;
    }

    game.on_init(*renderer);

    m_running = true;
    Clock clock;
    float accumulator = 0.0f;
    float fps_timer = 0.0f;
    uint32_t frame_count = 0;
    const uint64_t perf_freq = SDL_GetPerformanceFrequency();

    while (m_running) {
        const uint64_t frame_start = SDL_GetPerformanceCounter();

        float dt = clock.tick();
        m_last_dt = dt;
        if (dt > 0.25f) {
            dt = 0.25f;
        }

        const float dt_ms = dt * 1000.0f;
        if (m_smoothed_frame_ms <= 0.0f) {
            m_smoothed_frame_ms = dt_ms;
        } else {
            m_smoothed_frame_ms += (dt_ms - m_smoothed_frame_ms) * 0.1f;
        }

        Input::update();
        window.poll_events(m_running);

        accumulator += dt;
        while (accumulator >= m_config.fixed_timestep) {
            game.on_fixed_update(m_config.fixed_timestep);
            accumulator -= m_config.fixed_timestep;
        }

        m_fixed_alpha = (m_config.fixed_timestep > 0.0f)
                            ? std::clamp(accumulator / m_config.fixed_timestep, 0.0f, 1.0f)
                            : 0.0f;

        game.on_update(dt);

        renderer->begin_frame();
        game.on_render(*renderer);
        renderer->end_frame();

        if (!m_config.vsync && m_config.max_fps > 0.0f) {
            const float min_frame_s = 1.0f / m_config.max_fps;
            const uint64_t elapsed = SDL_GetPerformanceCounter() - frame_start;
            const float elapsed_s = static_cast<float>(elapsed) / static_cast<float>(perf_freq);
            if (elapsed_s < min_frame_s) {
                const double remain_ns =
                    static_cast<double>(min_frame_s - elapsed_s) * 1.0e9;
                if (remain_ns > 0.0) {
                    SDL_DelayPrecise(static_cast<Uint64>(remain_ns));
                }
            }
        }

        frame_count++;
        fps_timer += dt;
        if (fps_timer >= 1.0f) {
            m_fps = static_cast<float>(frame_count) / fps_timer;
            frame_count = 0;
            fps_timer = 0.0f;
        }
    }

    game.on_shutdown();
    SDL_Quit();
}

void Engine::quit() {
    m_running = false;
}

} // namespace cf
