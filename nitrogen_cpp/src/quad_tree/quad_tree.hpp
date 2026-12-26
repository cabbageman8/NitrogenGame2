#pragma once

#include <memory>
#include <vector>
#include <string>
#include <unordered_map>
#include "init_system/types.hpp"
#include "climate_system/climate_system.hpp"

namespace nitrogen {

// Quadtree node types
enum class NodeType {
    ROOT,
    BRANCH,
    LEAF
};

// Quadtree node structure for world generation
struct QuadTreeNode {
    // Node position in world coordinates (top-left corner)
    Point2f position;
    
    // Size of this node
    float size;
    
    // Node type (root, branch, leaf)
    NodeType type;
    
    // Climate data at this node level
    ClimateData climate_data;
    
    // For leaf nodes: tile data
    std::unordered_map<std::string, std::string> tile_data;  // material names
    
    // For branch nodes: child nodes (only populated if needed)
    std::vector<std::unique_ptr<QuadTreeNode>> children;
    
    // For root node: world dimensions
    int world_width = 0;
    int world_height = 0;

    QuadTreeNode(Point2f pos, float sz, NodeType node_type) 
        : position(pos), size(sz), type(node_type) {}
    
    // Get child node at index (0-3)
    QuadTreeNode* getChild(int index);
    
    // Create children for branch nodes
    void createChildren();
    
    // Generate deterministic world data for this node
    void generateWorldData();
    
    // Check if this node contains a specific tile coordinate
    bool containsTile(int x, int y) const;
    
    // Get the leaf node that contains this tile
    QuadTreeNode* getLeafNodeForTile(int x, int y);
};

// Quadtree class for managing world structure
class QuadTree {
public:
    QuadTree(int world_width = 1024, int world_height = 1024);
    ~QuadTree() = default;
    
    // Get tile data at position (x,y)
    std::unordered_map<std::string, std::string> getTileData(int x, int y) const;
    
    // Generate a section of the world around player position
    std::vector<std::pair<Point2f, std::unordered_map<std::string, std::string>>> 
        generateWorldSection(const Point2f& player_pos, float view_distance = 500.0f);
    
private:
    std::unique_ptr<QuadTreeNode> root_;
    int world_width_;
    int world_height_;
    int max_depth_;
    
    // Helper to recursively generate nodes
    void generateSection(QuadTreeNode* node, const Point2f& player_pos, 
                        float view_distance, std::vector<std::pair<Point2f, std::unordered_map<std::string, std::string>>>& results);
};

} // namespace nitrogen