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
