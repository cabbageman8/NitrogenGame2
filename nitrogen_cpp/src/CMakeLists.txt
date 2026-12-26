# Unit tests (added via add_subdirectory from the top-level CMakeLists.txt)

# ── Portable relative paths ─────────────────────────────────────────────────
# The project may be built on one machine and tested on another where the
# absolute path differs. We therefore avoid baking absolute paths into
# CTestTestfile.cmake. Instead we emit relative paths:
#
#   WORKING_DIRECTORY : relative to the top-level build dir (ctest's base)
#   COMMAND           : relative to WORKING_DIRECTORY
#   NITROGEN_SOURCE_DIR : "." (CWD == project root, assets at ./data/)

# Path from the top-level build dir to the source root (e.g. "..").
file(RELATIVE_PATH _CWD_REL_SRC "${CMAKE_BINARY_DIR}" "${CMAKE_SOURCE_DIR}")

# Path from the source root to this test's build dir (e.g. "build/tests").
file(RELATIVE_PATH _BIN_REL_FROM_SRC "${CMAKE_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}")

# --- Portable runtime library resolution -----------------------------------
# The main `nitrogen` executable is made self-contained by:
#   1. setting its RPATH to "$ORIGIN/lib" (where $ORIGIN == the build dir), and
#   2. bundling every non-system shared library into ${CMAKE_BINARY_DIR}/lib
#      (see bundle_runtime_deps.cmake).
#
# The test executables live in ${CMAKE_BINARY_DIR}/tests/, one level deeper.
# We give them the same treatment:
#   * RPATH = "$ORIGIN/../lib"  -> resolves to ${CMAKE_BINARY_DIR}/lib, which
#     is the exact same portable lib directory the main binary uses.
#   * --disable-new-dtags forces old-style DT_RPATH (transitive), so that
#     transitive deps of the bundled .so files also resolve via $ORIGIN.
# This makes the tests runnable on any machine that has this build tree,
# without depending on the host's system library layout.
set(_TEST_LIB_DIR "${CMAKE_BINARY_DIR}/lib")

# Unit test for TileManager
add_executable(test_tile_manager tile_manager/test_tile_manager.cpp)
target_link_libraries(test_tile_manager PRIVATE
    nitrogen_core
    GTest::gtest_main
)

# Unit test for ClimateSystem
add_executable(test_climate_system climate_system/test_climate_system.cpp)
target_link_libraries(test_climate_system PRIVATE
    nitrogen_core
    GTest::gtest_main
)

# Unit test for TextureAtlas (catches the missing data/*.png asset failures).
add_executable(test_texture_atlas texture_atlas/test_texture_atlas.cpp)
target_link_libraries(test_texture_atlas PRIVATE
    nitrogen_core
    GTest::gtest_main
)
# CWD will be the project source root (see WORKING_DIRECTORY below), so
# assets resolve as ./data/<name>.png.
target_compile_definitions(test_texture_atlas PRIVATE
    NITROGEN_SOURCE_DIR="."
)

# Unit test for RenderPipeline
add_executable(test_render_pipeline render_pipeline/test_render_pipeline.cpp)
target_link_libraries(test_render_pipeline PRIVATE
    nitrogen_core
    GTest::gtest_main
)

# Portable RPATH: make each test executable resolve shared libraries from the
# same ${CMAKE_BINARY_DIR}/lib directory that the main `nitrogen` binary uses.
foreach(_t test_tile_manager test_climate_system test_texture_atlas test_render_pipeline)
    target_link_options(${_t} PRIVATE "LINKER:--disable-new-dtags")
    set_target_properties(${_t} PROPERTIES
        BUILD_RPATH   "$ORIGIN/../lib"
        INSTALL_RPATH "$ORIGIN/../lib"
        SKIP_BUILD_RPATH OFF
        BUILD_WITH_INSTALL_RPATH TRUE
    )
endforeach()

# Register tests with fully relative paths so CTestTestfile.cmake is portable.
enable_testing()

add_test(NAME test_tile_manager
         COMMAND ${_BIN_REL_FROM_SRC}/test_tile_manager)
set_tests_properties(test_tile_manager PROPERTIES
    WORKING_DIRECTORY "${_CWD_REL_SRC}"
)

add_test(NAME test_climate_system
         COMMAND ${_BIN_REL_FROM_SRC}/test_climate_system)
set_tests_properties(test_climate_system PROPERTIES
    WORKING_DIRECTORY "${_CWD_REL_SRC}"
)

add_test(NAME test_texture_atlas
         COMMAND ${_BIN_REL_FROM_SRC}/test_texture_atlas)
set_tests_properties(test_texture_atlas PROPERTIES
    WORKING_DIRECTORY "${_CWD_REL_SRC}"
)

add_test(NAME test_render_pipeline
         COMMAND ${_BIN_REL_FROM_SRC}/test_render_pipeline)
set_tests_properties(test_render_pipeline PROPERTIES
    WORKING_DIRECTORY "${_CWD_REL_SRC}"
)
