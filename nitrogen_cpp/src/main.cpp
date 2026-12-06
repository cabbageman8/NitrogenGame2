#include "core/logger.hpp"
#include "world/tile_manager.hpp"
#include "world/climate_system.hpp"

#include <SDL3/SDL.h>
#include <string>

int main(int argc, char* argv[]) {
    (void)argc; (void)argv;

    using namespace nitrogen;

    Logger::SetLevel(Logger::Level::DEBUG);

    TileManager tm(75.0f);
    auto tiles = tm.GetAllTilesInViewport({100.0f, 100.0f});
    LOG_INFO("Tiles generated: " + std::to_string(tiles.size()));

    ClimateSystem climate;
    auto biome = climate.GetBiomeAt(100, 100);
    LOG_INFO("Climate: temp=" + std::to_string(climate.GetClimate(100, 100).temperature));

    return 0;
}
