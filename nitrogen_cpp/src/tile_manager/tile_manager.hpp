#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include "init_system/types.hpp"
#include "quad_tree/quad_tree.hpp"

namespace nitrogen {

// Forward declarations to avoid circular dependencies
class TileManager;

// Tile manager for world management using quadtree system
class TileManager {
public:
    TileManager(float tile_size);
    ~TileManager() = default;

    // Core operations
    void SetTile(int x, int y, const TileData& data, bool ground_only = false);
    TileData GetTile(int x, int y) const;
    std::vector<TileData> GetAllTilesInViewport(const Point2f& player_pos) const;
    

private:
    float tile_size_;
    
    // Quadtree for world data storage. Supports caching, and saving data.
    std::unique_ptr<QuadTree> quad_tree_;
};

} // namespace nitrogen
