#include <crazyfast/graphics/gpu_texture.h>
#include <SDL3/SDL.h>
#include <stb_image.h>

namespace cf {

GpuTexture load_gpu_texture(SDL_GPUDevice* device, const std::string& path) {
    GpuTexture tex;
    if (!device) {
        return tex;
    }

    int w, h, channels;
    unsigned char* data = stbi_load(path.c_str(), &w, &h, &channels, 4);
    if (!data) {
        SDL_Log("Failed to load GPU texture: %s", path.c_str());
        return tex;
    }

    tex.width = static_cast<uint32_t>(w);
    tex.height = static_cast<uint32_t>(h);

    SDL_GPUTextureCreateInfo tex_info = {};
    tex_info.type = SDL_GPU_TEXTURETYPE_2D;
    tex_info.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    tex_info.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
    tex_info.width = tex.width;
    tex_info.height = tex.height;
    tex_info.layer_count_or_depth = 1;
    tex_info.num_levels = 1;

    tex.texture = SDL_CreateGPUTexture(device, &tex_info);
    if (!tex.texture) {
        SDL_Log("SDL_CreateGPUTexture failed: %s", SDL_GetError());
        stbi_image_free(data);
        tex.width = 0;
        tex.height = 0;
        return tex;
    }

    const Uint32 bytes_per_row = tex.width * 4;
    const Uint32 image_size = bytes_per_row * tex.height;

    SDL_GPUTransferBufferCreateInfo tbuf_info = {};
    tbuf_info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    tbuf_info.size = image_size;
    SDL_GPUTransferBuffer* transfer = SDL_CreateGPUTransferBuffer(device, &tbuf_info);
    if (!transfer) {
        SDL_Log("CreateGPUTransferBuffer failed: %s", SDL_GetError());
        SDL_ReleaseGPUTexture(device, tex.texture);
        tex.texture = nullptr;
        tex.width = 0;
        tex.height = 0;
        stbi_image_free(data);
        return tex;
    }

    void* mapped = SDL_MapGPUTransferBuffer(device, transfer, false);
    if (mapped) {
        auto* dst = static_cast<unsigned char*>(mapped);
        for (Uint32 row = 0; row < tex.height; ++row) {
            SDL_memcpy(dst + row * bytes_per_row, data + row * bytes_per_row, bytes_per_row);
        }
        SDL_UnmapGPUTransferBuffer(device, transfer);
    }

    stbi_image_free(data);

    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(device);
    if (!cmd) {
        SDL_Log("AcquireGPUCommandBuffer failed: %s", SDL_GetError());
        SDL_ReleaseGPUTransferBuffer(device, transfer);
        SDL_ReleaseGPUTexture(device, tex.texture);
        tex.texture = nullptr;
        tex.width = 0;
        tex.height = 0;
        return tex;
    }

    SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(cmd);
    SDL_GPUTextureTransferInfo transfer_info = {};
    transfer_info.transfer_buffer = transfer;
    transfer_info.offset = 0;
    transfer_info.pixels_per_row = bytes_per_row;
    transfer_info.rows_per_layer = tex.height;

    SDL_GPUTextureRegion region = {};
    region.texture = tex.texture;
    region.w = tex.width;
    region.h = tex.height;
    region.d = 1;

    SDL_UploadToGPUTexture(copy, &transfer_info, &region, false);
    SDL_EndGPUCopyPass(copy);
    SDL_SubmitGPUCommandBuffer(cmd);
    SDL_ReleaseGPUTransferBuffer(device, transfer);
    SDL_WaitForGPUIdle(device);

    return tex;
}

void destroy_gpu_texture(SDL_GPUDevice* device, GpuTexture& texture) {
    if (device && texture.texture) {
        SDL_ReleaseGPUTexture(device, texture.texture);
        texture.texture = nullptr;
        texture.width = 0;
        texture.height = 0;
    }
}

} // namespace cf
