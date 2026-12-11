cmake_minimum_required(VERSION 3.16)
project(render3d VERSION 0.1.0 LANGUAGES CXX
        DESCRIPTION "Header-light software 3D rendering library (no GPU/SDL/ImGui)")

# ---------------------------------------------------------------------------
# Options
# ---------------------------------------------------------------------------
option(RENDER3D_BUILD_TESTS    "Build render3d unit tests" OFF)
option(RENDER3D_BUILD_DOCS     "Build Doxygen API documentation" OFF)
option(RENDER3D_BUILD_EXAMPLES "Build example programs" OFF)
option(RENDER3D_ENABLE_OPENMP  "Parallelize vertex processing with OpenMP" OFF)

# ---------------------------------------------------------------------------
# Library target
# ---------------------------------------------------------------------------
# The renderer is mostly header-only; these are the few compiled units.
file(GLOB_RECURSE RENDER3D_SOURCES CONFIGURE_DEPENDS
     ${CMAKE_CURRENT_SOURCE_DIR}/include/render3d/*.cpp)

add_library(render3d STATIC ${RENDER3D_SOURCES})
add_library(render3d::render3d ALIAS render3d)

target_include_directories(render3d PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>)

target_compile_features(render3d PUBLIC cxx_std_17)

if(MSVC)
    target_compile_options(render3d PRIVATE /W4)
else()
    target_compile_options(render3d PRIVATE -Wall -Wextra $<$<CONFIG:Release>:-O3>)
endif()

# The rasterizer is header-only, so OpenMP flags must reach consumers (PUBLIC).
if(RENDER3D_ENABLE_OPENMP)
    find_package(OpenMP REQUIRED)
    target_link_libraries(render3d PUBLIC OpenMP::OpenMP_CXX)
endif()

# ---------------------------------------------------------------------------
# Examples
# ---------------------------------------------------------------------------
if(RENDER3D_BUILD_EXAMPLES)
    add_subdirectory(examples/minimal)
endif()

# ---------------------------------------------------------------------------
# Tests (Google Test via FetchContent)
# ---------------------------------------------------------------------------
if(RENDER3D_BUILD_TESTS)
    enable_testing()
    include(FetchContent)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.14.0
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    foreach(test_name test_math test_transform test_ecs)
        add_executable(${test_name} tests/${test_name}.cpp)
        target_link_libraries(${test_name} PRIVATE render3d GTest::gtest_main)
        set_target_properties(${test_name} PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
    endforeach()

    include(GoogleTest)
    gtest_discover_tests(test_math)
    gtest_discover_tests(test_transform)
    gtest_discover_tests(test_ecs)
endif()

# ---------------------------------------------------------------------------
# Documentation (Doxygen)
# ---------------------------------------------------------------------------
if(RENDER3D_BUILD_DOCS)
    find_package(Doxygen REQUIRED)
    set(DOXYGEN_INPUT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/include/render3d)
    set(DOXYGEN_OUTPUT_DIR ${CMAKE_CURRENT_BINARY_DIR}/docs)
    configure_file(${CMAKE_CURRENT_SOURCE_DIR}/Doxyfile.in
                   ${CMAKE_CURRENT_BINARY_DIR}/Doxyfile @ONLY)
    add_custom_target(docs
        COMMAND ${DOXYGEN_EXECUTABLE} ${CMAKE_CURRENT_BINARY_DIR}/Doxyfile
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        COMMENT "Generating API documentation with Doxygen"
        VERBATIM)
endif()
