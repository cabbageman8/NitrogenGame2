cmake_minimum_required(VERSION 3.20)

project(NitrogenCPlusPlus VERSION 0.1.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Options
option(USE_VULKAN "Use Vulkan for GPU rendering" ON)
option(BUILD_TESTS "Build GTest unit tests" ON)

# Include directories
include_directories(${CMAKE_SOURCE_DIR}/src)

# Find SDL3
find_package(SDL3 REQUIRED CONFIG)
if(NOT SDL3_FOUND AND TARGET SDL3::SDL3)
    message(STATUS "Using SDL3 without CMake package")
    add_library(SDL3::SDL3 INTERFACE IMPORTED)
endif()

# Find OpenGL
find_package(OpenGL REQUIRED)

# Find SDL3_image (PNG loading)
find_package(SDL3_image QUIET CONFIG)
if(NOT TARGET SDL3_image::SDL3_image)
    # Fallback: locate the library and headers manually.
    find_library(SDL3_IMAGE_LIB NAMES SDL3_image PATHS /usr/lib /usr/local/lib)
    find_path(SDL3_IMAGE_INCLUDE_DIR NAMES SDL3_image/SDL_image.h PATHS /usr/include /usr/local/include)
    if(SDL3_IMAGE_LIB AND SDL3_IMAGE_INCLUDE_DIR)
        message(STATUS "Using SDL3_image without CMake package: ${SDL3_IMAGE_LIB}")
        add_library(SDL3_image::SDL3_image UNKNOWN IMPORTED)
        set_target_properties(SDL3_image::SDL3_image PROPERTIES
            IMPORTED_LOCATION "${SDL3_IMAGE_LIB}"
            INTERFACE_INCLUDE_DIRECTORIES "${SDL3_IMAGE_INCLUDE_DIR}")
    else()
        message(FATAL_ERROR "SDL3_image not found (need libsdl3-image-dev)")
    endif()
endif()


# Vulkan
if(USE_VULKAN)
    find_package(Vulkan REQUIRED)
    if(NOT Vulkan_FOUND)
        message(STATUS "Vulkan SDK not found. Using system loader.")
    endif()
endif()

# GTest
if(BUILD_TESTS)
    enable_testing()
    find_package(GTest REQUIRED)
endif()

# Core library (everything except main.cpp)
add_library(nitrogen_core STATIC
    src/climate_system/climate_system.cpp
    src/tile_manager/tile_manager.cpp
    src/quad_tree/quad_tree.cpp
    src/logger/logger.cpp
    src/init_system/init_system.cpp
    src/texture_atlas/texture_atlas.cpp
    src/render_pipeline/render_pipeline.cpp
    src/entity_system/entity_system.cpp
    src/network_layer/network_layer.cpp
)

# Set include directories - only the source directory to let files find their own headers
target_include_directories(nitrogen_core PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)
target_link_libraries(nitrogen_core PUBLIC
    SDL3::SDL3
    SDL3_image::SDL3_image
    OpenGL::GL
    Vulkan::Vulkan
)


# Main executable
add_executable(nitrogen src/main.cpp)
target_link_libraries(nitrogen PRIVATE nitrogen_core)

# --- Runtime library bundling -------------------------------------------------
# The binary is built inside the Docker container but executed on the host, so
# shared libraries that exist only in the container (e.g. libSDL3_image.so.0,
# libSDL3.so.0, libpulsecommon, libjpeg, libtiff, ...) are not found by the
# host's dynamic linker. To keep the executable self-contained we:
#   1. point nitrogen's RPATH at "$ORIGIN/lib" (a ./lib dir next to the binary),
#   2. copy every non-system shared-library dependency into that ./lib dir at
#      build time (using ldd to enumerate them), and
#   3. patch each bundled .so so it carries RPATH="$ORIGIN" so that transitive
#      deps (e.g. libpulsecommon needed by libSDL3) resolve relative to the
#      shared library's own location.
#
# WHY OLD-STYLE DT_RPATH (not DT_RUNPATH):
#   DT_RUNPATH is only consulted when resolving an object's *direct* dependencies,
#   so a transitive dep such as libpulsecommon-17.0.so (needed by libSDL3, not by
#   nitrogen itself) would fail to resolve on a host that does not have it in its
#   default search path. Old-style DT_RPATH is searched transitively for every
#   loaded object, which is exactly what we need so the bundled ./lib directory is
#   used to satisfy the whole dependency closure. We therefore force the linker to
#   emit DT_RPATH by passing --disable-new-dtags.
set(NITROGEN_LIB_DIR "${CMAKE_BINARY_DIR}/lib")

# Force old-style DT_RPATH (not DT_RUNPATH) on the executable.
target_link_options(nitrogen PRIVATE "LINKER:--disable-new-dtags")

set_target_properties(nitrogen PROPERTIES
    BUILD_RPATH   "$ORIGIN/lib"
    INSTALL_RPATH "$ORIGIN/lib"
    # Keep the build-tree RPATH (do not strip it on install).
    SKIP_BUILD_RPATH OFF
    # Ensure RPATH is set during build
    BUILD_WITH_INSTALL_RPATH TRUE
)

# NOTE: a POST_BUILD custom command cannot take file dependencies (CMP0175), so
# it only re-runs when the binary is relinked. To make edits to the bundling
# script always take effect, we use an OUTPUT-based custom command instead —
# that form *does* support DEPENDS on both the nitrogen target and the script.
set(_NITROGEN_BUNDLE_STAMP "${CMAKE_BINARY_DIR}/nitrogen_bundle.stamp")
add_custom_command(
    OUTPUT ${_NITROGEN_BUNDLE_STAMP}
    COMMAND ${CMAKE_COMMAND}
            -DNITROGEN_BINARY=${CMAKE_BINARY_DIR}/nitrogen
            -DNITROGEN_LIB_DIR=${NITROGEN_LIB_DIR}
            -P ${CMAKE_SOURCE_DIR}/bundle_runtime_deps.cmake
    COMMAND ${CMAKE_COMMAND} -E touch ${_NITROGEN_BUNDLE_STAMP}
    DEPENDS nitrogen ${CMAKE_SOURCE_DIR}/bundle_runtime_deps.cmake
    COMMENT "Bundling runtime dependencies into lib/ next to nitrogen"
)
add_custom_target(nitrogen_bundle ALL DEPENDS ${_NITROGEN_BUNDLE_STAMP})

# Header files (install list)
set(HEADERS
    src/init_system/init_system.hpp
    src/logger/logger.hpp
    src/tile_manager/tile_manager.hpp
    src/climate_system/climate_system.hpp
    src/entity_system/entity_system.hpp
    src/entity_system/player_entity.hpp
    src/render_pipeline/render_pipeline.hpp
    src/texture_atlas/texture_atlas.hpp
    src/network_layer/network_layer.hpp
)

if(BUILD_TESTS)
    # Unit tests live in src/CMakeLists.txt (per-module test executables).
    add_subdirectory(src)
endif()

# Install rules
install(TARGETS nitrogen DESTINATION bin)
install(FILES ${HEADERS} DESTINATION include/nitrogen)

message(STATUS "Nitrogen C++ project configured")
message(STATUS "  Vulkan: ${USE_VULKAN}")
message(STATUS "  Build tests: ${BUILD_TESTS}")
