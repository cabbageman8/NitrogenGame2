#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include "init_system/types.hpp"
#include "quad_tree/quad_tree.hpp"

namespace nitrogen {

// Forward declarations to avoid circular dependencies
class TileManager;

// Tile data structure matching the Python version's tiered tile data
struct TileData {
    std::string ground_material;      // Ground layer (dirt, grass, etc.)
    std::vector<TileData> stacked_layers;  // Additional layers (objects, items, roof)
    float height = 0.0f;              // Vertical position within tile
};

// Tile manager for world management using quadtree system
class TileManager {
public:
    TileManager(float tile_size);
    ~TileManager() = default;

    // Core operations
    void SetTile(int x, int y, const TileData& data, bool ground_only = false);
    TileData GetTile(int x, int y) const;
    std::vector<TileData> GetAllTilesInViewport(const Point2f& player_pos) const;
    
    // New quadtree-based methods
    std::vector<std::pair<Point2f, std::unordered_map<std::string, std::string>>> 
        GenerateWorldSection(const Point2f& player_pos, float view_distance = 500.0f) const;

private:
    float tile_size_;
    int world_width_ = 1024;
    int world_height_ = 1024;
    
    // Quadtree for world management
    std::unique_ptr<QuadTree> quad_tree_;
};

} // namespace nitrogen
