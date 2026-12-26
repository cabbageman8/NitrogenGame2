#include <gtest/gtest.h>
#include "tile_manager/tile_manager.hpp"

using namespace nitrogen;

// Test TileManager basic operations
TEST(TileManagerTest, Constructor) {
    TileManager tm(75.0f);
    
    // Check that we can create a TileManager without crashing
    EXPECT_TRUE(tm.GetTile(0, 0).ground_material.empty());
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
