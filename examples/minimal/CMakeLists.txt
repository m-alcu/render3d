cmake_minimum_required(VERSION 3.16)
project(render3d_minimal_example LANGUAGES CXX)

# This example builds both ways:
#  - as part of the render3d tree (the render3d target already exists), or
#  - standalone, fetching the library from its repository.
include(FetchContent)

if(NOT TARGET render3d::render3d)
    FetchContent_Declare(
        render3d
        GIT_REPOSITORY https://github.com/m-alcu/render3d.git
        GIT_TAG master
    )
    FetchContent_MakeAvailable(render3d)
endif()

FetchContent_Declare(
    SDL3
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG release-3.2.18
)
FetchContent_MakeAvailable(SDL3)

add_executable(minimal main.cpp)
target_link_libraries(minimal PRIVATE render3d::render3d SDL3::SDL3)
target_compile_features(minimal PRIVATE cxx_std_17)
