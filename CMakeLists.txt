cmake_minimum_required(VERSION 3.20)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

project(3d_spatial_engine LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 5.5
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(raylib)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(main
    app/main.cpp
    src/particle.cpp
    src/grid.cpp
    src/random.cpp
    src/physics.cpp
    src/octtree.cpp
    src/cube.cpp
)

target_include_directories(main PRIVATE include)
target_link_libraries(main PRIVATE raylib)

add_executable(benchmark
benchmark/benchmark.cpp
src/particle.cpp
src/physics.cpp
src/random.cpp
src/cube.cpp
src/octtree.cpp)

target_include_directories(benchmark PRIVATE include)
target_link_libraries(benchmark PRIVATE raylib)
