#pragma once

#include <string>
#include <vector>

namespace nitrogen {

// TODO: This class should make use of the branch data in the world tree
// traceBranchData can get values from the root of the world to the given tile
// These values can use a weighted sum to determine temperature, moisture, and altitude values.

// Per-tile climate sample (temperature, moisture, altitude)
struct ClimateData {
    float temperature = 25.0f;
    float moisture = 50.0f;
    float altitude = 0.0f;
};

// Climate system for biome determination (header-only implementation)
class ClimateSystem {
public:
    static constexpr int NUM_BIOMES_X = 4;
    static constexpr int NUM_BIOMES_Y = 3;

    // TODO: this should be a 3d lookup table relating temperature, moisture, and altitude values to specific biomes.
    // matching Python version
    inline static const std::vector<std::string> AVAILABLE_BIOME_NAMES{
        "alpinetundra", "steppe", "wetforest",
        "moistforest", "desertscrub", "dryforest",
        "thornwoodland", "desert", "sea"
    };

    ClimateData GetClimate(int64_t x, int64_t y) const;
    std::string GetBiomeAt(int64_t x, int64_t y) const;

private:
    float base_temperature_ = 25.0f;
    float base_humidity_ = 40.0f;
};

} // namespace nitrogen
