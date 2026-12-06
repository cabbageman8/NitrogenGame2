cmake_minimum_required(VERSION 3.20)

project(NitrogenCPlusPlus VERSION 0.1.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Options
option(USE_VULKAN "Use Vulkan for GPU rendering" ON)
option(BUILD_TESTS "Build GTest unit tests" ON)

# Include directories
include_directories(${CMAKE_SOURCE_DIR}/include)

# Find SDL3
find_package(SDL3 REQUIRED CONFIG)
if(NOT SDL3_FOUND AND TARGET SDL3::SDL3)
    message(STATUS "Using SDL3 without CMake package")
    add_library(SDL3::SDL3 INTERFACE IMPORTED)
endif()

# Find OpenGL
find_package(OpenGL REQUIRED)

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
    src/world/climate_system.cpp
    src/world/tile_manager.cpp
    src/core/logger.cpp
    src/core/init_system.cpp
)

target_include_directories(nitrogen_core PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(nitrogen_core PUBLIC
    SDL3::SDL3
    OpenGL::GL
    Vulkan::Vulkan
)

# Main executable
add_executable(nitrogen src/main.cpp)
target_link_libraries(nitrogen PRIVATE nitrogen_core)

# Header files (install list)
set(HEADERS
    include/core/init_system.hpp
    include/core/logger.hpp
    include/world/tile_manager.hpp
    include/world/climate_system.hpp
    include/entities/entity_system.hpp
    include/entities/player_entity.hpp
    include/renderer/render_pipeline.hpp
    include/renderer/texture_atlas.hpp
    include/networking/network_layer.hpp
)

if(BUILD_TESTS)
    # Unit tests
    add_subdirectory(tests)
endif()

# Install rules
install(TARGETS nitrogen DESTINATION bin)
install(FILES ${HEADERS} DESTINATION include/nitrogen)

message(STATUS "Nitrogen C++ project configured")
message(STATUS "  Vulkan: ${USE_VULKAN}")
message(STATUS "  Build tests: ${BUILD_TESTS}")
