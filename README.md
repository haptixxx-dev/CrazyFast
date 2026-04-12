# CrazyFast

C++20 game/engine sandbox built on SDL3, GLM, EnTT, and Box2D.

## Build

```bash
git submodule update --init --recursive
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build
```

Run the sample: `./build/sandbox/CrazyFast_Sandbox` (path may vary slightly by generator).

## Rendering backends

The engine uses `cf::IRenderer`. Two implementations are available:

- **`cf::SdlRenderer`** — SDL3 high-level `SDL_Renderer` (filled rects and `SDL_Texture` blits).
- **`cf::GpuRenderer`** — SDL3 **`SDL_GPU`** (Vulkan-style command buffers, SPIR-V shaders, batched quads).

`cf::Game` receives `IRenderer&` in `on_init` / `on_render`. Choose the backend with `cf::EngineConfig::renderer_backend` (`cf::RendererBackend::Sdl2D` or `cf::RendererBackend::Gpu`).

CMake option **`CRAZYFAST_USE_GPU_BY_DEFAULT`** (default **ON** on the GPU feature branch) sets the default `EngineConfig` backend to GPU. Turn it off with `-DCRAZYFAST_USE_GPU_BY_DEFAULT=OFF` to default to `SdlRenderer`, or set `renderer_backend = cf::RendererBackend::Sdl2D` in code.

If GPU device creation fails (missing driver, headless/dummy video, and so on), the engine **falls back** to `SdlRenderer` and logs a message.

### Shaders (GPU path)

Configure requires **`glslc`** (e.g. Vulkan SDK or shaderc) so CMake can compile GLSL in `engine/shaders/` to SPIR-V in the build tree. The engine loads those `.spv` blobs at runtime via `CRAZYFAST_ENGINE_SHADER_DIR`.

### Textures

- SDL path: `cf::load_texture(SDL_Renderer*, path)` → `cf::Texture` with `SDL_Texture*`.
- GPU path: `cf::load_gpu_texture(SDL_GPUDevice*, path)` → `cf::GpuTexture` with `SDL_GPUTexture*`. Use `IRenderer::draw_textured_quad(..., const GpuTexture&, ...)` on the GPU backend; `SDL_Texture*` overloads are for `SdlRenderer` only.

## GPU development branch / worktree

SDL_GPU work is developed on branch **`feature/gpu-renderer`**. A typical layout is a second worktree next to the main clone, for example:

```bash
git worktree add ../CrazyFast-gpu -b feature/gpu-renderer
```

Use that worktree for GPU-related changes so the default branch stays stable until the backend is merged.

## Coordinates

The GPU renderer matches the existing SDL pixel convention: top-left origin, **Y increasing downward**, with the clip matrix derived from **`SDL_GetWindowSizeInPixels`** so high-DPI / drawable size stays consistent with `SDL_WINDOW_HIGH_PIXEL_DENSITY`.
