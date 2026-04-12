#pragma once

#include <SDL3/SDL.h>
#include <glm/vec2.hpp>
#include <glm/vec4.hpp>
#include <glm/mat4x4.hpp>
#include <cstdint>

struct SDL_GPUDevice;

namespace cf {

struct GpuTexture; // defined in gpu_texture.h

class IRenderer {
public:
    virtual ~IRenderer() = default;

    virtual bool is_valid() const = 0;

    virtual void begin_frame() = 0;
    virtual void end_frame() = 0;

    virtual void clear(float r, float g, float b, float a = 1.0f) = 0;

    virtual void draw_quad(glm::vec2 position, glm::vec2 size, glm::vec4 color) = 0;

    virtual void draw_textured_quad(glm::vec2 position, glm::vec2 size, SDL_Texture* texture,
                                    glm::vec4 uv_rect = {0, 0, 1, 1},
                                    glm::vec4 tint = {1, 1, 1, 1}) = 0;

    virtual void draw_textured_quad(glm::vec2 position, glm::vec2 size, const GpuTexture& texture,
                                    glm::vec4 uv_rect = {0, 0, 1, 1},
                                    glm::vec4 tint = {1, 1, 1, 1}) = 0;

    virtual void set_view_projection(const glm::mat4& vp) = 0;

    virtual SDL_Window* get_window() const = 0;

    virtual uint32_t get_draw_calls() const = 0;

    virtual SDL_Renderer* get_sdl_renderer() const { return nullptr; }

    virtual SDL_GPUDevice* get_gpu_device() const { return nullptr; }
};

} // namespace cf
