#pragma once

#include <crazyfast/graphics/irenderer.h>

#include <SDL3/SDL_gpu.h>

#include <glm/mat4x4.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace cf {

struct GpuTexture;

class GpuRenderer final : public IRenderer {
public:
    GpuRenderer(SDL_Window* window, bool vsync = true);
    ~GpuRenderer() override;

    GpuRenderer(const GpuRenderer&) = delete;
    GpuRenderer& operator=(const GpuRenderer&) = delete;

    bool is_valid() const override { return m_device != nullptr && m_pipeline_solid != nullptr; }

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

    SDL_Window* get_window() const override { return m_window; }

    uint32_t get_draw_calls() const override { return m_draw_calls; }

    SDL_GPUDevice* get_gpu_device() const override { return m_device; }

private:
    struct Vertex {
        float x, y;
        float r, g, b, a;
        float u, v;
    };

    struct DrawOp {
        bool textured = false;
        size_t first_vertex = 0;
        uint32_t vertex_count = 0;
        const GpuTexture* texture = nullptr;
    };

    bool create_shaders();
    bool create_pipelines(SDL_GPUTextureFormat color_format);
    void destroy_gpu_resources();
    bool ensure_vertex_capacity(Uint32 needed_bytes);
    static glm::mat4 clip_from_pixel_bounds(float width, float height);

    SDL_Window* m_window = nullptr;
    SDL_GPUDevice* m_device = nullptr;
    bool m_vsync = true;

    SDL_GPUSampler* m_sampler = nullptr;
    SDL_GPUShader* m_vertex_shader = nullptr;
    SDL_GPUShader* m_fragment_shader_solid = nullptr;
    SDL_GPUShader* m_fragment_shader_textured = nullptr;
    SDL_GPUGraphicsPipeline* m_pipeline_solid = nullptr;
    SDL_GPUGraphicsPipeline* m_pipeline_textured = nullptr;

    SDL_GPUBuffer* m_vertex_buffer = nullptr;
    SDL_GPUTransferBuffer* m_transfer_buffer = nullptr;
    Uint32 m_buffer_capacity = 0;

    glm::mat4 m_view_projection{1.0f};
    float m_clear_color[4] = {0.1f, 0.1f, 0.1f, 1.0f};
    uint32_t m_draw_calls = 0;

    std::vector<Vertex> m_vertices;
    std::vector<DrawOp> m_ops;
};

} // namespace cf
