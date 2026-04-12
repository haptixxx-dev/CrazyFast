#include <crazyfast/graphics/gpu_renderer.h>
#include <crazyfast/graphics/gpu_texture.h>

#include <SDL3/SDL.h>

#include <cstring>
#include <iterator>
#include <string>

#ifndef CRAZYFAST_ENGINE_SHADER_DIR
#define CRAZYFAST_ENGINE_SHADER_DIR "."
#endif

namespace cf {

namespace {

std::vector<uint8_t> load_binary_file(const std::string& path) {
    std::vector<uint8_t> out;
    size_t size = 0;
    void* data = SDL_LoadFile(path.c_str(), &size);
    if (!data || size == 0) {
        SDL_Log("GpuRenderer: failed to load shader file: %s", path.c_str());
        SDL_free(data);
        return out;
    }
    out.resize(size);
    std::memcpy(out.data(), data, size);
    SDL_free(data);
    return out;
}

} // namespace

GpuRenderer::GpuRenderer(SDL_Window* window, bool vsync)
    : m_window(window), m_vsync(vsync) {
    if (!m_window) {
        return;
    }

    m_device = SDL_CreateGPUDevice(
        SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXIL | SDL_GPU_SHADERFORMAT_MSL |
            SDL_GPU_SHADERFORMAT_METALLIB,
        true, nullptr);
    if (!m_device) {
        SDL_Log("SDL_CreateGPUDevice failed: %s", SDL_GetError());
        return;
    }

    if (!SDL_ClaimWindowForGPUDevice(m_device, m_window)) {
        SDL_Log("SDL_ClaimWindowForGPUDevice failed: %s", SDL_GetError());
        SDL_DestroyGPUDevice(m_device);
        m_device = nullptr;
        return;
    }

    SDL_SetGPUSwapchainParameters(
        m_device, m_window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR,
        vsync ? SDL_GPU_PRESENTMODE_VSYNC : SDL_GPU_PRESENTMODE_IMMEDIATE);

    SDL_GPUSamplerCreateInfo samp = {};
    samp.min_filter = SDL_GPU_FILTER_LINEAR;
    samp.mag_filter = SDL_GPU_FILTER_LINEAR;
    samp.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_LINEAR;
    samp.address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    samp.address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    samp.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    samp.mip_lod_bias = 0.0f;
    samp.min_lod = -1000.0f;
    samp.max_lod = 1000.0f;
    samp.enable_anisotropy = false;
    samp.max_anisotropy = 1.0f;
    samp.enable_compare = false;
    m_sampler = SDL_CreateGPUSampler(m_device, &samp);
    if (!m_sampler) {
        SDL_Log("SDL_CreateGPUSampler failed: %s", SDL_GetError());
        destroy_gpu_resources();
        return;
    }

    if (!create_shaders()) {
        destroy_gpu_resources();
        return;
    }

    const SDL_GPUTextureFormat color_format = SDL_GetGPUSwapchainTextureFormat(m_device, m_window);
    if (!create_pipelines(color_format)) {
        destroy_gpu_resources();
        return;
    }

    if (!ensure_vertex_capacity(256 * 1024)) {
        destroy_gpu_resources();
    }
}

GpuRenderer::~GpuRenderer() {
    destroy_gpu_resources();
}

bool GpuRenderer::create_shaders() {
    const std::string dir = CRAZYFAST_ENGINE_SHADER_DIR;
    std::vector<uint8_t> vert_spv = load_binary_file(dir + "/sprite.vert.spv");
    std::vector<uint8_t> solid_spv = load_binary_file(dir + "/sprite.frag.spv");
    std::vector<uint8_t> tex_spv = load_binary_file(dir + "/sprite_textured.frag.spv");
    if (vert_spv.empty() || solid_spv.empty() || tex_spv.empty()) {
        return false;
    }

    SDL_GPUShaderFormat fmt = SDL_GPU_SHADERFORMAT_SPIRV;

    SDL_GPUShaderCreateInfo vs_info = {};
    vs_info.entrypoint = "main";
    vs_info.code = vert_spv.data();
    vs_info.code_size = vert_spv.size();
    vs_info.format = fmt;
    vs_info.stage = SDL_GPU_SHADERSTAGE_VERTEX;
    vs_info.num_samplers = 0;
    vs_info.num_storage_textures = 0;
    vs_info.num_storage_buffers = 0;
    vs_info.num_uniform_buffers = 1;

    SDL_GPUShaderCreateInfo fs_solid = {};
    fs_solid.entrypoint = "main";
    fs_solid.code = solid_spv.data();
    fs_solid.code_size = solid_spv.size();
    fs_solid.format = fmt;
    fs_solid.stage = SDL_GPU_SHADERSTAGE_FRAGMENT;
    fs_solid.num_samplers = 0;
    fs_solid.num_storage_textures = 0;
    fs_solid.num_storage_buffers = 0;
    fs_solid.num_uniform_buffers = 0;

    SDL_GPUShaderCreateInfo fs_tex = {};
    fs_tex.entrypoint = "main";
    fs_tex.code = tex_spv.data();
    fs_tex.code_size = tex_spv.size();
    fs_tex.format = fmt;
    fs_tex.stage = SDL_GPU_SHADERSTAGE_FRAGMENT;
    fs_tex.num_samplers = 1;
    fs_tex.num_storage_textures = 0;
    fs_tex.num_storage_buffers = 0;
    fs_tex.num_uniform_buffers = 0;

    m_vertex_shader = SDL_CreateGPUShader(m_device, &vs_info);
    m_fragment_shader_solid = SDL_CreateGPUShader(m_device, &fs_solid);
    m_fragment_shader_textured = SDL_CreateGPUShader(m_device, &fs_tex);
    if (!m_vertex_shader || !m_fragment_shader_solid || !m_fragment_shader_textured) {
        SDL_Log("SDL_CreateGPUShader failed: %s", SDL_GetError());
        return false;
    }
    return true;
}

bool GpuRenderer::create_pipelines(SDL_GPUTextureFormat color_format) {
    SDL_GPUVertexBufferDescription vb_desc = {};
    vb_desc.slot = 0;
    vb_desc.pitch = sizeof(Vertex);
    vb_desc.input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;
    vb_desc.instance_step_rate = 0;

    SDL_GPUVertexAttribute attrs[3] = {};
    attrs[0].location = 0;
    attrs[0].buffer_slot = 0;
    attrs[0].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2;
    attrs[0].offset = offsetof(Vertex, x);

    attrs[1].location = 1;
    attrs[1].buffer_slot = 0;
    attrs[1].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4;
    attrs[1].offset = offsetof(Vertex, r);

    attrs[2].location = 2;
    attrs[2].buffer_slot = 0;
    attrs[2].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2;
    attrs[2].offset = offsetof(Vertex, u);

    SDL_GPUVertexInputState vin = {};
    vin.vertex_buffer_descriptions = &vb_desc;
    vin.num_vertex_buffers = 1;
    vin.vertex_attributes = attrs;
    vin.num_vertex_attributes = 3;

    SDL_GPURasterizerState rs = {};
    rs.fill_mode = SDL_GPU_FILLMODE_FILL;
    rs.cull_mode = SDL_GPU_CULLMODE_NONE;
    rs.front_face = SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE;
    rs.enable_depth_bias = false;
    rs.enable_depth_clip = false;

    SDL_GPUMultisampleState ms = {};
    ms.sample_count = SDL_GPU_SAMPLECOUNT_1;
    ms.enable_mask = false;

    SDL_GPUDepthStencilState ds = {};
    ds.enable_depth_test = false;
    ds.enable_depth_write = false;
    ds.enable_stencil_test = false;

    SDL_GPUColorTargetBlendState blend = {};
    blend.enable_blend = true;
    blend.src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
    blend.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
    blend.color_blend_op = SDL_GPU_BLENDOP_ADD;
    blend.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
    blend.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
    blend.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
    blend.color_write_mask = SDL_GPU_COLORCOMPONENT_R | SDL_GPU_COLORCOMPONENT_G |
                             SDL_GPU_COLORCOMPONENT_B | SDL_GPU_COLORCOMPONENT_A;

    SDL_GPUColorTargetDescription ct = {};
    ct.format = color_format;
    ct.blend_state = blend;

    SDL_GPUGraphicsPipelineTargetInfo targets = {};
    targets.color_target_descriptions = &ct;
    targets.num_color_targets = 1;
    targets.has_depth_stencil_target = false;

    SDL_GPUGraphicsPipelineCreateInfo pipe = {};
    pipe.vertex_shader = m_vertex_shader;
    pipe.vertex_input_state = vin;
    pipe.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    pipe.rasterizer_state = rs;
    pipe.multisample_state = ms;
    pipe.depth_stencil_state = ds;
    pipe.target_info = targets;

    pipe.fragment_shader = m_fragment_shader_solid;
    m_pipeline_solid = SDL_CreateGPUGraphicsPipeline(m_device, &pipe);
    pipe.fragment_shader = m_fragment_shader_textured;
    m_pipeline_textured = SDL_CreateGPUGraphicsPipeline(m_device, &pipe);

    if (!m_pipeline_solid || !m_pipeline_textured) {
        SDL_Log("SDL_CreateGPUGraphicsPipeline failed: %s", SDL_GetError());
        return false;
    }
    return true;
}

void GpuRenderer::destroy_gpu_resources() {
    if (m_device) {
        SDL_WaitForGPUIdle(m_device);
    }
    if (m_device && m_window) {
        SDL_ReleaseWindowFromGPUDevice(m_device, m_window);
    }
    if (m_pipeline_solid) {
        SDL_ReleaseGPUGraphicsPipeline(m_device, m_pipeline_solid);
        m_pipeline_solid = nullptr;
    }
    if (m_pipeline_textured) {
        SDL_ReleaseGPUGraphicsPipeline(m_device, m_pipeline_textured);
        m_pipeline_textured = nullptr;
    }
    if (m_vertex_shader) {
        SDL_ReleaseGPUShader(m_device, m_vertex_shader);
        m_vertex_shader = nullptr;
    }
    if (m_fragment_shader_solid) {
        SDL_ReleaseGPUShader(m_device, m_fragment_shader_solid);
        m_fragment_shader_solid = nullptr;
    }
    if (m_fragment_shader_textured) {
        SDL_ReleaseGPUShader(m_device, m_fragment_shader_textured);
        m_fragment_shader_textured = nullptr;
    }
    if (m_sampler) {
        SDL_ReleaseGPUSampler(m_device, m_sampler);
        m_sampler = nullptr;
    }
    if (m_vertex_buffer) {
        SDL_ReleaseGPUBuffer(m_device, m_vertex_buffer);
        m_vertex_buffer = nullptr;
    }
    if (m_transfer_buffer) {
        SDL_ReleaseGPUTransferBuffer(m_device, m_transfer_buffer);
        m_transfer_buffer = nullptr;
    }
    m_buffer_capacity = 0;
    if (m_device) {
        SDL_DestroyGPUDevice(m_device);
        m_device = nullptr;
    }
}

bool GpuRenderer::ensure_vertex_capacity(Uint32 needed_bytes) {
    if (needed_bytes <= m_buffer_capacity && m_vertex_buffer && m_transfer_buffer) {
        return true;
    }
    if (m_device && m_vertex_buffer) {
        SDL_ReleaseGPUBuffer(m_device, m_vertex_buffer);
        m_vertex_buffer = nullptr;
    }
    if (m_device && m_transfer_buffer) {
        SDL_ReleaseGPUTransferBuffer(m_device, m_transfer_buffer);
        m_transfer_buffer = nullptr;
    }
    m_buffer_capacity = 0;
    if (!m_device) {
        return false;
    }

    SDL_GPUBufferCreateInfo buf_info = {};
    buf_info.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
    buf_info.size = needed_bytes;
    m_vertex_buffer = SDL_CreateGPUBuffer(m_device, &buf_info);

    SDL_GPUTransferBufferCreateInfo t_info = {};
    t_info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    t_info.size = needed_bytes;
    m_transfer_buffer = SDL_CreateGPUTransferBuffer(m_device, &t_info);

    if (!m_vertex_buffer || !m_transfer_buffer) {
        SDL_Log("GpuRenderer: buffer allocation failed: %s", SDL_GetError());
        if (m_vertex_buffer) {
            SDL_ReleaseGPUBuffer(m_device, m_vertex_buffer);
            m_vertex_buffer = nullptr;
        }
        if (m_transfer_buffer) {
            SDL_ReleaseGPUTransferBuffer(m_device, m_transfer_buffer);
            m_transfer_buffer = nullptr;
        }
        return false;
    }
    m_buffer_capacity = needed_bytes;
    return true;
}

glm::mat4 GpuRenderer::clip_from_pixel_bounds(float width, float height) {
    if (width <= 0.0f || height <= 0.0f) {
        return glm::mat4(1.0f);
    }
    const float sx = 2.0f / width;
    const float sy = -2.0f / height;
    return glm::mat4(
        sx, 0.0f, 0.0f, 0.0f,  //
        0.0f, sy, 0.0f, 0.0f,  //
        0.0f, 0.0f, 1.0f, 0.0f, //
        -1.0f, 1.0f, 0.0f, 1.0f);
}

void GpuRenderer::begin_frame() {
    m_vertices.clear();
    m_ops.clear();
    m_draw_calls = 0;
}

void GpuRenderer::end_frame() {
    if (!m_device || !m_pipeline_solid || !m_window) {
        return;
    }

    int dw = 0, dh = 0;
    if (!SDL_GetWindowSizeInPixels(m_window, &dw, &dh) || dw <= 0 || dh <= 0) {
        return;
    }

    const glm::mat4 clip = clip_from_pixel_bounds(static_cast<float>(dw), static_cast<float>(dh));
    const glm::mat4 mvp = clip * m_view_projection;

    const Uint32 vbytes = static_cast<Uint32>(m_vertices.size() * sizeof(Vertex));

    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(m_device);
    if (!cmd) {
        SDL_Log("AcquireGPUCommandBuffer failed: %s", SDL_GetError());
        return;
    }

    if (vbytes > 0 && !ensure_vertex_capacity(vbytes)) {
        SDL_SubmitGPUCommandBuffer(cmd);
        return;
    }

    if (vbytes > 0 && m_transfer_buffer && !m_vertices.empty()) {
        void* mapped = SDL_MapGPUTransferBuffer(m_device, m_transfer_buffer, false);
        if (mapped) {
            std::memcpy(mapped, m_vertices.data(), vbytes);
            SDL_UnmapGPUTransferBuffer(m_device, m_transfer_buffer);
        }
        SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(cmd);
        SDL_GPUTransferBufferLocation src = {};
        src.transfer_buffer = m_transfer_buffer;
        src.offset = 0;
        SDL_GPUBufferRegion dst = {};
        dst.buffer = m_vertex_buffer;
        dst.offset = 0;
        dst.size = vbytes;
        SDL_UploadToGPUBuffer(copy, &src, &dst, false);
        SDL_EndGPUCopyPass(copy);
    }

    SDL_GPUTexture* swap_tex = nullptr;
    Uint32 swap_w = 0, swap_h = 0;
    SDL_WaitAndAcquireGPUSwapchainTexture(cmd, m_window, &swap_tex, &swap_w, &swap_h);

    if (swap_tex != nullptr) {
        SDL_FColor clear{};
        clear.r = m_clear_color[0];
        clear.g = m_clear_color[1];
        clear.b = m_clear_color[2];
        clear.a = m_clear_color[3];

        SDL_GPUColorTargetInfo target = {};
        target.texture = swap_tex;
        target.clear_color = clear;
        target.load_op = SDL_GPU_LOADOP_CLEAR;
        target.store_op = SDL_GPU_STOREOP_STORE;
        target.mip_level = 0;
        target.layer_or_depth_plane = 0;
        target.cycle = false;

        SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(cmd, &target, 1, nullptr);
        if (pass) {
            SDL_GPUViewport vp = {};
            vp.x = 0.0f;
            vp.y = 0.0f;
            vp.w = static_cast<float>(swap_w);
            vp.h = static_cast<float>(swap_h);
            vp.min_depth = 0.0f;
            vp.max_depth = 1.0f;
            SDL_SetGPUViewport(pass, &vp);

            SDL_GPUBufferBinding vb_bind = {};
            vb_bind.buffer = m_vertex_buffer;
            vb_bind.offset = 0;

            for (const DrawOp& op : m_ops) {
                const bool textured = op.textured && op.texture && op.texture->texture;
                if (textured) {
                    SDL_BindGPUGraphicsPipeline(pass, m_pipeline_textured);
                    SDL_GPUTextureSamplerBinding bind = {};
                    bind.texture = op.texture->texture;
                    bind.sampler = m_sampler;
                    SDL_BindGPUFragmentSamplers(pass, 0, &bind, 1);
                } else {
                    SDL_BindGPUGraphicsPipeline(pass, m_pipeline_solid);
                }

                SDL_PushGPUVertexUniformData(cmd, 0, &mvp, sizeof(mvp));
                vb_bind.offset = static_cast<Uint32>(op.first_vertex * sizeof(Vertex));
                SDL_BindGPUVertexBuffers(pass, 0, &vb_bind, 1);
                SDL_DrawGPUPrimitives(pass, op.vertex_count, 1, 0, 0);
            }

            SDL_EndGPURenderPass(pass);
        }
    }

    SDL_SubmitGPUCommandBuffer(cmd);
}

void GpuRenderer::clear(float r, float g, float b, float a) {
    m_clear_color[0] = r;
    m_clear_color[1] = g;
    m_clear_color[2] = b;
    m_clear_color[3] = a;
}

void GpuRenderer::draw_quad(glm::vec2 position, glm::vec2 size, glm::vec4 color) {
    if (!m_device) {
        return;
    }
    glm::vec4 t = m_view_projection * glm::vec4(position, 0.0f, 1.0f);
    const glm::vec2 c(t.x, t.y);
    const float hx = size.x * 0.5f;
    const float hy = size.y * 0.5f;
    const size_t base = m_vertices.size();
    const Vertex quad[6] = {
        {c.x - hx, c.y - hy, color.r, color.g, color.b, color.a, 0.0f, 0.0f},
        {c.x + hx, c.y - hy, color.r, color.g, color.b, color.a, 0.0f, 0.0f},
        {c.x + hx, c.y + hy, color.r, color.g, color.b, color.a, 0.0f, 0.0f},
        {c.x - hx, c.y - hy, color.r, color.g, color.b, color.a, 0.0f, 0.0f},
        {c.x + hx, c.y + hy, color.r, color.g, color.b, color.a, 0.0f, 0.0f},
        {c.x - hx, c.y + hy, color.r, color.g, color.b, color.a, 0.0f, 0.0f},
    };
    m_vertices.insert(m_vertices.end(), std::begin(quad), std::end(quad));
    DrawOp op{};
    op.textured = false;
    op.first_vertex = base;
    op.vertex_count = 6;
    op.texture = nullptr;
    m_ops.push_back(op);
    m_draw_calls++;
}

void GpuRenderer::draw_textured_quad(glm::vec2 position, glm::vec2 size, SDL_Texture*, glm::vec4,
                                     glm::vec4) {
    (void)position;
    (void)size;
}

void GpuRenderer::draw_textured_quad(glm::vec2 position, glm::vec2 size, const GpuTexture& texture,
                                     glm::vec4 uv_rect, glm::vec4 tint) {
    if (!m_device || !texture.texture) {
        return;
    }
    glm::vec4 tcol(tint.r, tint.g, tint.b, tint.a);
    glm::vec4 t = m_view_projection * glm::vec4(position, 0.0f, 1.0f);
    const glm::vec2 c(t.x, t.y);
    const float hx = size.x * 0.5f;
    const float hy = size.y * 0.5f;
    const float ux = uv_rect.x;
    const float uy = uv_rect.y;
    const float uw = uv_rect.z;
    const float uh = uv_rect.w;
    const size_t base = m_vertices.size();
    const Vertex quad[6] = {
        {c.x - hx, c.y - hy, tcol.r, tcol.g, tcol.b, tcol.a, ux, uy},
        {c.x + hx, c.y - hy, tcol.r, tcol.g, tcol.b, tcol.a, ux + uw, uy},
        {c.x + hx, c.y + hy, tcol.r, tcol.g, tcol.b, tcol.a, ux + uw, uy + uh},
        {c.x - hx, c.y - hy, tcol.r, tcol.g, tcol.b, tcol.a, ux, uy},
        {c.x + hx, c.y + hy, tcol.r, tcol.g, tcol.b, tcol.a, ux + uw, uy + uh},
        {c.x - hx, c.y + hy, tcol.r, tcol.g, tcol.b, tcol.a, ux, uy + uh},
    };
    m_vertices.insert(m_vertices.end(), std::begin(quad), std::end(quad));
    DrawOp op{};
    op.textured = true;
    op.first_vertex = base;
    op.vertex_count = 6;
    op.texture = &texture;
    m_ops.push_back(op);
    m_draw_calls++;
}

void GpuRenderer::set_view_projection(const glm::mat4& vp) {
    m_view_projection = vp;
}

} // namespace cf
