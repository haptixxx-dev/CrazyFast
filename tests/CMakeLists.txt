include(FetchContent)
FetchContent_Declare(
    Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.7.1
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(Catch2)

add_executable(CrazyFast_Tests
    test_ecs.cpp
    test_physics.cpp
    test_camera.cpp
)

target_link_libraries(CrazyFast_Tests PRIVATE
    CrazyFast_Engine
    Catch2::Catch2WithMain
)

include(Catch)
catch_discover_tests(CrazyFast_Tests)
