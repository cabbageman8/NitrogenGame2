#pragma once

#include <string>
#include <vector>

namespace nitrogen {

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

    // Biome names matching Python version
    inline static const std::vector<std::string> AVAILABLE_BIOME_NAMES{
        "alpinetundra", "steppe", "wetforest",
        "moistforest", "desertscrub", "dryforest",
        "thornwoodland", "desert", "sea"
    };

    ClimateData GetClimate(int x, int y) const;
    std::string GetBiomeAt(int x, int y) const;

private:
    int world_width_ = 1024;
    int world_height_ = 1024;
    float base_temperature_ = 25.0f;
    float base_humidity_ = 40.0f;
};

} // namespace nitrogen
