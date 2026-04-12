cmake_minimum_required(VERSION 3.24)
project(CrazyFast VERSION 0.1.0 LANGUAGES C CXX)

include(FetchContent)

option(CRAZYFAST_ENABLE_TRACY
    "Enable Tracy profiler hooks (link TracyClient; connect with Tracy GUI)"
    OFF)

if(CRAZYFAST_ENABLE_TRACY)
    set(TRACY_ON_DEMAND ON CACHE BOOL "Tracy: low overhead until profiler connects" FORCE)
    FetchContent_Declare(
        tracy
        GIT_REPOSITORY https://github.com/wolfpld/tracy.git
        GIT_TAG v0.11.1
        GIT_SHALLOW TRUE
        GIT_PROGRESS TRUE
    )
    FetchContent_MakeAvailable(tracy)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Release optimizations
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG")

# SDL3
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
add_subdirectory(extern/SDL)

# GLM
add_subdirectory(extern/glm)

# EnTT
add_subdirectory(extern/entt)

# Box2D
set(BOX2D_SAMPLES OFF CACHE BOOL "" FORCE)
set(BOX2D_UNIT_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory(extern/box2d)

# Engine and sandbox
add_subdirectory(engine)
add_subdirectory(sandbox)

# Tests
option(CRAZYFAST_BUILD_TESTS "Build tests" ON)
if(CRAZYFAST_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
