set(_cf_game_lib "libcrazyfast_game${CMAKE_SHARED_LIBRARY_SUFFIX}")

if(CRAZYFAST_HOT_RELOAD)
    add_library(CrazyFast_Game SHARED game.cpp)
    target_compile_definitions(CrazyFast_Game PRIVATE CRAZYFAST_GAME_SHARED)
    target_link_libraries(CrazyFast_Game PRIVATE CrazyFast_Engine)
    set_target_properties(CrazyFast_Game PROPERTIES OUTPUT_NAME "crazyfast_game")

    add_executable(CrazyFast_Sandbox hot_reload_host.cpp)
    target_link_libraries(CrazyFast_Sandbox PRIVATE CrazyFast_Engine)
    if(UNIX AND NOT APPLE)
        target_link_libraries(CrazyFast_Sandbox PRIVATE dl)
    endif()
    target_compile_definitions(CrazyFast_Sandbox
        PRIVATE "CRAZYFAST_GAME_LIB_NAME=\"${_cf_game_lib}\""
    )

    set(_cf_sandbox_outdir "${CMAKE_BINARY_DIR}")
    set_target_properties(CrazyFast_Sandbox CrazyFast_Game PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${_cf_sandbox_outdir}"
        LIBRARY_OUTPUT_DIRECTORY "${_cf_sandbox_outdir}"
        ARCHIVE_OUTPUT_DIRECTORY "${_cf_sandbox_outdir}"
    )
    add_dependencies(CrazyFast_Sandbox CrazyFast_Game)
else()
    add_executable(CrazyFast_Sandbox main.cpp game.cpp)
    target_link_libraries(CrazyFast_Sandbox PRIVATE CrazyFast_Engine)
endif()
