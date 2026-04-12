#pragma once

#include <crazyfast/graphics/irenderer.h>

namespace cf {

class SdlRenderer final : public IRenderer {
public:
    SdlRenderer(SDL_Window* window, bool vsync = true);
    ~SdlRenderer() override;

    SdlRenderer(const SdlRenderer&) = delete;
    SdlRenderer& operator=(const SdlRenderer&) = delete;

    bool is_valid() const override { return m_renderer != nullptr; }

    void begin_frame() override;
    void end_frame() override;

    void clear(float r, float g, float b, float a = 1.0f) override;

    void draw_quad(glm::vec2 position, glm::vec2 size, glm::vec4 color) override;

    void draw_textured_quad(glm::vec2 position, glm::vec2 size, SDL_Texture* texture,
                            glm::vec4 uv_rect = {0, 0, 1, 1},
                            glm::vec4 tint = {1, 1, 1, 1}) override;

    void draw_textured_quad(glm::vec2 position, glm::vec2 size, const GpuTexture& texture,
                            glm::vec4 uv_rect = {0, 0, 1, 1},
                            glm::vec4 tint = {1, 1, 1, 1}) override;

    void set_view_projection(const glm::mat4& vp) override;

    SDL_Renderer* get_sdl_renderer() const override { return m_renderer; }
    SDL_Window* get_window() const override { return m_window; }

    uint32_t get_draw_calls() const override { return m_draw_calls; }

private:
    SDL_Window* m_window = nullptr;
    SDL_Renderer* m_renderer = nullptr;

    glm::mat4 m_view_projection{1.0f};
    float m_clear_color[4] = {0.1f, 0.1f, 0.1f, 1.0f};
    uint32_t m_draw_calls = 0;
};

} // namespace cf
