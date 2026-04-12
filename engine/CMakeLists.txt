set(ENGINE_SOURCES
    src/engine.cpp
    src/window.cpp
    src/sdl_renderer.cpp
    src/gpu_renderer.cpp
    src/gpu_texture.cpp
    src/input.cpp
    src/asset_manager.cpp
    src/audio.cpp
    src/physics.cpp
    src/scene.cpp
    src/texture.cpp
)

set(ENGINE_SHADERS_DIR ${CMAKE_CURRENT_SOURCE_DIR}/shaders)
set(ENGINE_SHADERS_OUT_DIR ${CMAKE_CURRENT_BINARY_DIR}/shaders)
file(MAKE_DIRECTORY ${ENGINE_SHADERS_OUT_DIR})

find_program(GLSLC glslc HINTS "$ENV{VULKAN_SDK}/bin")
if(NOT GLSLC)
    message(FATAL_ERROR "glslc not found (install shaderc or Vulkan SDK); required for GPU renderer SPIR-V")
endif()

set(SPV_SPRITE_VERT ${ENGINE_SHADERS_OUT_DIR}/sprite.vert.spv)
set(SPV_SPRITE_FRAG ${ENGINE_SHADERS_OUT_DIR}/sprite.frag.spv)
set(SPV_SPRITE_TEX_FRAG ${ENGINE_SHADERS_OUT_DIR}/sprite_textured.frag.spv)

add_custom_command(
    OUTPUT ${SPV_SPRITE_VERT}
    COMMAND ${GLSLC} ${ENGINE_SHADERS_DIR}/sprite.vert -o ${SPV_SPRITE_VERT} --target-env=vulkan1.2
    DEPENDS ${ENGINE_SHADERS_DIR}/sprite.vert
    COMMENT "Compile sprite.vert SPIR-V"
)

add_custom_command(
    OUTPUT ${SPV_SPRITE_FRAG}
    COMMAND ${GLSLC} ${ENGINE_SHADERS_DIR}/sprite.frag -o ${SPV_SPRITE_FRAG} --target-env=vulkan1.2
    DEPENDS ${ENGINE_SHADERS_DIR}/sprite.frag
    COMMENT "Compile sprite.frag SPIR-V"
)

add_custom_command(
    OUTPUT ${SPV_SPRITE_TEX_FRAG}
    COMMAND ${GLSLC} ${ENGINE_SHADERS_DIR}/sprite_textured.frag -o ${SPV_SPRITE_TEX_FRAG} --target-env=vulkan1.2
    DEPENDS ${ENGINE_SHADERS_DIR}/sprite_textured.frag
    COMMENT "Compile sprite_textured.frag SPIR-V"
)

add_custom_target(cf_engine_shaders ALL DEPENDS ${SPV_SPRITE_VERT} ${SPV_SPRITE_FRAG} ${SPV_SPRITE_TEX_FRAG})

# ImGui sources (compiled as part of engine)
set(IMGUI_DIR ${CMAKE_SOURCE_DIR}/extern/imgui)
set(IMGUI_SOURCES
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_demo.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
)

# stb implementation
set(STB_SOURCES src/stb_impl.cpp)

if(CRAZYFAST_HOT_RELOAD)
    add_library(CrazyFast_Engine SHARED ${ENGINE_SOURCES} ${IMGUI_SOURCES} ${STB_SOURCES})
    set_target_properties(CrazyFast_Engine PROPERTIES POSITION_INDEPENDENT_CODE ON)
else()
    add_library(CrazyFast_Engine STATIC ${ENGINE_SOURCES} ${IMGUI_SOURCES} ${STB_SOURCES})
endif()
add_dependencies(CrazyFast_Engine cf_engine_shaders)

target_include_directories(CrazyFast_Engine PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_include_directories(CrazyFast_Engine PRIVATE
    ${IMGUI_DIR}
    ${CMAKE_SOURCE_DIR}/extern/stb
)

target_link_libraries(CrazyFast_Engine PUBLIC
    SDL3::SDL3-static
    glm::glm
    EnTT::EnTT
    box2d
)

target_compile_definitions(CrazyFast_Engine PUBLIC
    GLM_FORCE_RADIANS
    GLM_FORCE_DEPTH_ZERO_TO_ONE
)

target_compile_definitions(CrazyFast_Engine PRIVATE
    "CRAZYFAST_ENGINE_SHADER_DIR=\"${ENGINE_SHADERS_OUT_DIR}\""
)

if(CRAZYFAST_USE_GPU_BY_DEFAULT)
    target_compile_definitions(CrazyFast_Engine PUBLIC CRAZYFAST_USE_GPU_BY_DEFAULT=1)
endif()
