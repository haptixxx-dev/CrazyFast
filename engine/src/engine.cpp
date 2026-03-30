#include <crazyfast/core/engine.h>
#include <crazyfast/core/window.h>
#include <crazyfast/core/time.h>
#include <crazyfast/core/input.h>
#include <crazyfast/graphics/renderer.h>
#include <SDL3/SDL.h>

namespace cf {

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

    Window window(m_config.title, m_config.width, m_config.height);
    Renderer renderer(window.get_handle());

    game.on_init(renderer);

    m_running = true;
    Clock clock;
    float accumulator = 0.0f;
    float fps_timer = 0.0f;
    uint32_t frame_count = 0;

    while (m_running) {
        float dt = clock.tick();
        if (dt > 0.25f) dt = 0.25f;

        Input::update();
        window.poll_events(m_running);

        accumulator += dt;
        while (accumulator >= m_config.fixed_timestep) {
            game.on_fixed_update(m_config.fixed_timestep);
            accumulator -= m_config.fixed_timestep;
        }

        game.on_update(dt);

        renderer.begin_frame();
        game.on_render(renderer);
        renderer.end_frame();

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
