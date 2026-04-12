set(ENGINE_SOURCES
    src/engine.cpp
    src/window.cpp
    src/renderer.cpp
    src/input.cpp
    src/asset_manager.cpp
    src/audio.cpp
    src/physics.cpp
    src/scene.cpp
    src/texture.cpp
)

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

add_library(CrazyFast_Engine STATIC ${ENGINE_SOURCES} ${IMGUI_SOURCES} ${STB_SOURCES})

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

if(CRAZYFAST_ENABLE_TRACY)
    target_link_libraries(CrazyFast_Engine PUBLIC Tracy::TracyClient)
endif()
