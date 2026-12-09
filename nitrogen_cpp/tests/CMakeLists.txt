# Unit tests (added via add_subdirectory from the top-level CMakeLists.txt)

# Unit test for TileManager
add_executable(test_tile_manager test_tile_manager.cpp)
target_link_libraries(test_tile_manager PRIVATE
    nitrogen_core
    GTest::gtest_main
)
add_test(NAME test_tile_manager COMMAND test_tile_manager)

# Unit test for ClimateSystem
add_executable(test_climate_system test_climate_system.cpp)
target_link_libraries(test_climate_system PRIVATE
    nitrogen_core
    GTest::gtest_main
)
add_test(NAME test_climate_system COMMAND test_climate_system)

# Unit test for TextureAtlas (catches the missing data/*.png asset failures).
add_executable(test_texture_atlas test_texture_atlas.cpp)
target_link_libraries(test_texture_atlas PRIVATE
    nitrogen_core
    GTest::gtest_main
)
# Tests resolve data assets relative to the CMake source directory so they
# work regardless of the test's working directory (see test_texture_atlas.cpp).
target_compile_definitions(test_texture_atlas PRIVATE
    NITROGEN_SOURCE_DIR="${CMAKE_SOURCE_DIR}"
)
add_test(NAME test_texture_atlas COMMAND test_texture_atlas)
set_tests_properties(test_texture_atlas PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})

