#pragma once

#include <SDL3/SDL.h>
#include <glm/vec2.hpp>
#include <glm/vec4.hpp>
#include <glm/mat4x4.hpp>
#include <cstdint>

namespace cf {

class Renderer {
public:
    Renderer(SDL_Window* window, bool vsync = true);
    ~Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    bool is_valid() const { return m_renderer != nullptr; }

    void begin_frame();
    void end_frame();

    void clear(float r, float g, float b, float a = 1.0f);

    void draw_quad(glm::vec2 position, glm::vec2 size, glm::vec4 color);
    void draw_textured_quad(glm::vec2 position, glm::vec2 size,
                            SDL_Texture* texture,
                            glm::vec4 uv_rect = {0, 0, 1, 1},
                            glm::vec4 tint = {1, 1, 1, 1});

    void set_view_projection(const glm::mat4& vp);

    SDL_Renderer* get_sdl_renderer() const { return m_renderer; }
    SDL_Window* get_window() const { return m_window; }

    uint32_t get_draw_calls() const { return m_draw_calls; }

private:
    SDL_Window* m_window = nullptr;
    SDL_Renderer* m_renderer = nullptr;

    glm::mat4 m_view_projection{1.0f};
    float m_clear_color[4] = {0.1f, 0.1f, 0.1f, 1.0f};
    uint32_t m_draw_calls = 0;
};

} // namespace cf
