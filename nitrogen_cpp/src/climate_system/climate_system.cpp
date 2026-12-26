#include "climate_system/climate_system.hpp"

#include <cmath>
#include <algorithm>

namespace nitrogen {

ClimateData ClimateSystem::GetClimate(int x, int y) const {
    // Ported from Python get_climate() — uses sine/cosine noise
    float fx = static_cast<float>(x) / 100.0f;
    float fy = static_cast<float>(y) / 100.0f;

    auto clamp01 = [](float v) { return std::max(0.001f, std::min(0.999f, v)); };

    float temp_raw = (std::sin(0.70688f * fy) * std::sin(0.08321f * fy) *
                      std::sin(1.20191f * fy + 1.07952f * fx) +
                      std::cos(1.83391f * fx / 5.0f - 1.00643f * fy / 5.0f) *
                      std::cos(0.27705f * fx / 5.0f)) / 2.0f + 0.5f;

    float moist_raw = (std::sin(0.56554f * fy) * std::sin(0.49491f * fy) *
                       std::sin(1.63167f * fy + 1.36682f * fx) +
                       std::cos(1.19063f * fx / 7.0f - 1.52815f * fy / 7.0f) *
                       std::cos(0.13701f * fx / 7.0f)) / 2.0f + 0.5f;

    float alt_raw = (std::sin(0.48967f * fy / 2.0f) * std::sin(0.32156f * fy / 2.0f) *
                     std::sin(1.78655f * fy / 2.0f + 1.68442f * fx / 2.0f) +
                     std::cos(1.18567f * fx / 9.0f - 1.36988f * fy / 9.0f) *
                     std::cos(0.15346f * fx / 9.0f)) / 2.0f + 0.5f;

    ClimateData data;
    data.temperature = clamp01(temp_raw) * 35.0f + 10.0f;   // [10, 45]
    data.moisture    = clamp01(moist_raw) * 75.0f;           // [0, 75]
    data.altitude    = clamp01(alt_raw) * 100.0f;            // [0, 100]
    return data;
}

std::string ClimateSystem::GetBiomeAt(int x, int y) const {
    auto climate = GetClimate(x, y);

    // Low altitude → sea (matches Python: altitude < 20 → biomes[8])
    if (climate.altitude < 20.0f) {
        return "sea";
    }

    // Pick a biome based on temperature and moisture bands.
    // This is a simplified mapping; the full Python version uses a
    // data-driven biome_map table loaded from JSON.
    int temp_band = std::min(3, static_cast<int>(climate.temperature / 45.0f * 4.0f));
    int moist_band = std::min(5, static_cast<int>(climate.moisture / 100.0f * 6.0f));

    // 4×3 grid → index into AVAILABLE_BIOME_NAMES (9 entries)
    int idx = temp_band * NUM_BIOMES_Y + moist_band;
    if (idx < 0 || idx >= static_cast<int>(AVAILABLE_BIOME_NAMES.size())) {
        idx = 0;
    }

    return AVAILABLE_BIOME_NAMES[idx];
}

} // namespace nitrogen
