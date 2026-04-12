#include <crazyfast/graphics/renderer.h>
#include <glm/gtc/matrix_transform.hpp>

namespace cf {

Renderer::Renderer(SDL_Window* window, bool vsync) : m_window(window) {
    m_renderer = SDL_CreateRenderer(m_window, nullptr);
    if (!m_renderer) {
        SDL_Log("Failed to create renderer: %s", SDL_GetError());
        return;
    }
    SDL_SetRenderVSync(m_renderer, vsync ? 1 : 0);
}

Renderer::~Renderer() {
    if (m_renderer) {
        SDL_DestroyRenderer(m_renderer);
    }
}

void Renderer::begin_frame() {
    if (!m_renderer) {
        return;
    }
    m_draw_calls = 0;
    SDL_SetRenderDrawColorFloat(m_renderer, m_clear_color[0], m_clear_color[1],
                                 m_clear_color[2], m_clear_color[3]);
    SDL_RenderClear(m_renderer);
}

void Renderer::end_frame() {
    if (!m_renderer) {
        return;
    }
    SDL_RenderPresent(m_renderer);
}

void Renderer::clear(float r, float g, float b, float a) {
    m_clear_color[0] = r;
    m_clear_color[1] = g;
    m_clear_color[2] = b;
    m_clear_color[3] = a;
}

void Renderer::draw_quad(glm::vec2 position, glm::vec2 size, glm::vec4 color) {
    if (!m_renderer) {
        return;
    }
    // Apply view-projection transform
    glm::vec4 transformed = m_view_projection * glm::vec4(position, 0.0f, 1.0f);

    SDL_FRect rect;
    rect.x = transformed.x - size.x * 0.5f;
    rect.y = transformed.y - size.y * 0.5f;
    rect.w = size.x;
    rect.h = size.y;

    SDL_SetRenderDrawColorFloat(m_renderer, color.r, color.g, color.b, color.a);
    SDL_RenderFillRect(m_renderer, &rect);
    m_draw_calls++;
}

void Renderer::draw_textured_quad(glm::vec2 position, glm::vec2 size,
                                   SDL_Texture* texture,
                                   glm::vec4 uv_rect, glm::vec4 tint) {
    if (!m_renderer) {
        return;
    }
    glm::vec4 transformed = m_view_projection * glm::vec4(position, 0.0f, 1.0f);

    // Get texture dimensions for UV -> pixel conversion
    float tw, th;
    SDL_GetTextureSize(texture, &tw, &th);

    SDL_FRect src;
    src.x = uv_rect.x * tw;
    src.y = uv_rect.y * th;
    src.w = uv_rect.z * tw;
    src.h = uv_rect.w * th;

    SDL_FRect dst;
    dst.x = transformed.x - size.x * 0.5f;
    dst.y = transformed.y - size.y * 0.5f;
    dst.w = size.x;
    dst.h = size.y;

    SDL_SetTextureColorModFloat(texture, tint.r, tint.g, tint.b);
    SDL_SetTextureAlphaModFloat(texture, tint.a);
    SDL_RenderTexture(m_renderer, texture, &src, &dst);
    m_draw_calls++;
}

void Renderer::set_view_projection(const glm::mat4& vp) {
    m_view_projection = vp;
}

} // namespace cf
