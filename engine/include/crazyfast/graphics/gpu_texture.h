#pragma once

#include <SDL3/SDL_gpu.h>
#include <string>
#include <cstdint>

struct SDL_GPUDevice;

namespace cf {

struct GpuTexture {
    SDL_GPUTexture* texture = nullptr;
    uint32_t width = 0;
    uint32_t height = 0;
};

GpuTexture load_gpu_texture(SDL_GPUDevice* device, const std::string& path);
void destroy_gpu_texture(SDL_GPUDevice* device, GpuTexture& texture);

} // namespace cf
