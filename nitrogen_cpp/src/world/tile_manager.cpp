#include "world/tile_manager.hpp"
#include <algorithm>
#include <cmath>

namespace nitrogen {

TileManager::TileManager(float tile_size)
    : tile_size_(tile_size)
{
    world_width_ = 1024;
    world_height_ = 1024;

    // Initialize tiles array
    tiles_.resize(world_width_, std::vector<TileStorage>(world_height_));
}

TileData TileManager::GetTile(int x, int y) const {
    if (x < 0 || x >= world_width_ || y < 0 || y >= world_height_)
        return {};

    const auto& tile = tiles_[x][y];
    TileData result;
    result.ground_material = tile.ground;

    // Get topmost object
    for (const auto& [index, obj] : tile.objects) {
        if (!obj.stacked_layers.empty()) {
            result.stacked_layers = obj.stacked_layers;
        }
    }

    return result;
}

std::vector<TileData> TileManager::GetAllTilesInViewport(
    const Point2f& player_pos) const
{
    std::vector<TileData> visible_tiles;

    // Calculate visible range based on player position
    int start_x = static_cast<int>(std::floor(player_pos.x / tile_size_));
    int end_x = static_cast<int>(std::ceil((player_pos.x + 1920.0f) / tile_size_)) + 1;
    int start_y = static_cast<int>(std::floor(player_pos.y / tile_size_));
    int end_y = static_cast<int>(std::ceil((player_pos.y + 1080.0f) / tile_size_)) + 1;

    for (int x = std::max(0, start_x);
         x < std::min(world_width_, end_x); ++x) {
        for (int y = std::max(0, start_y);
             y < std::min(world_height_, end_y); ++y) {
            TileData tile = GetTile(x, y);
            if (!tile.stacked_layers.empty() || !tile.ground_material.empty()) {
                visible_tiles.push_back(tile);
            }
        }
    }

    return visible_tiles;
}

} // namespace nitrogen
