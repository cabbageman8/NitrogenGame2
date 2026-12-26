#include <gtest/gtest.h>
#include "climate_system/climate_system.hpp"

using namespace nitrogen;

TEST(ClimateSystemTest, GetBiomeAt) {
    ClimateSystem climate;
    
    // Should return a valid biome name
    std::string biome = climate.GetBiomeAt(100, 100);
    EXPECT_NE(biome, "");
}

TEST(ClimateSystemTest, GetClimate) {
    ClimateSystem climate;
    
    ClimateData data = climate.GetClimate(100, 100);
    
    // Check that we get reasonable values
    EXPECT_LE(data.temperature, 60.0f);
    EXPECT_GE(data.moisture, 0.0f);
    EXPECT_LE(data.altitude, 5000.0f);
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
