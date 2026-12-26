#include "tile_manager/tile_manager.hpp"
#include <algorithm>
#include <cmath>

namespace nitrogen {

TileManager::TileManager(float tile_size)
    : tile_size_(tile_size)
{
    world_width_ = 1024;
    world_height_ = 1024;
    
    // Initialize quadtree
    quad_tree_ = std::make_unique<QuadTree>(world_width_, world_height_);
}

TileData TileManager::GetTile(int x, int y) const {
    // Use quadtree to get tile data
    auto tile_data = quad_tree_->getTileData(x, y);
    
    TileData result;
    if (tile_data.find("material") != tile_data.end()) {
        result.ground_material = tile_data.at("material");
    }
    
    return result;
}

std::vector<TileData> TileManager::GetAllTilesInViewport(
    const Point2f& player_pos) const
{
    std::vector<TileData> visible_tiles;
    
    // Use quadtree to generate world section around player
    auto world_section = this->GenerateWorldSection(player_pos, 500.0f);
    
    for (const auto& [position, tile_data] : world_section) {
        TileData tile;
        if (tile_data.find("material") != tile_data.end()) {
            tile.ground_material = tile_data.at("material");
        }
        visible_tiles.push_back(tile);
    }

    return visible_tiles;
}

std::vector<std::pair<Point2f, std::unordered_map<std::string, std::string>>> 
TileManager::GenerateWorldSection(const Point2f& player_pos, float view_distance) const {
    if (quad_tree_) {
        return quad_tree_->generateWorldSection(player_pos, view_distance);
    }
    return {};
}

} // namespace nitrogen
