#include "quad_tree/quad_tree.hpp"
#include "logger/logger.hpp"
#include <cmath>

namespace nitrogen {

QuadTreeNode* QuadTreeNode::getChild(int index) {
    if (type != NodeType::BRANCH || children.empty()) {
        return nullptr;
    }
    return children[index].get();
}

void QuadTreeNode::createChildren() {
    if (type != NodeType::BRANCH) {
        return;
    }
    
    // Create 4 child nodes
    for (int i = 0; i < 4; ++i) {
        float child_size = size / 2.0f;
        Point2f child_pos;
        
        // Calculate position based on quadrant
        if (i == 0) {  // Top-left
            child_pos = position;
        } else if (i == 1) {  // Top-right
            child_pos = Point2f(position.x + child_size, position.y);
        } else if (i == 2) {  // Bottom-left
            child_pos = Point2f(position.x, position.y + child_size);
        } else {  // Bottom-right
            child_pos = Point2f(position.x + child_size, position.y + child_size);
        }
        
        children.push_back(std::make_unique<QuadTreeNode>(child_pos, child_size, NodeType::LEAF));
    }
}

void QuadTreeNode::generateWorldData() {
    // Generate climate data for this node using fractal noise approach
    if (type == NodeType::ROOT) {
        // Root node has world dimensions
        world_width = static_cast<int>(position.x + size);
        world_height = static_cast<int>(position.y + size);
    }
    
    // For leaf nodes, generate tile data based on coordinates and climate
    if (type == NodeType::LEAF) {
        // Simple deterministic approach - in a real implementation this would be more complex
        int center_x = static_cast<int>(position.x + size / 2.0f);
        int center_y = static_cast<int>(position.y + size / 2.0f);

        // Determine biome based on climate
        ClimateSystem climate;
        std::string biome = climate.GetBiomeAt(center_x, center_y);

        // Assign tile material based on biome (names must match texture atlas keys)
        if (biome == "sea") {
            tile_data["material"] = "water";
        } else if (biome.find("desert") != std::string::npos || biome.find("sand") != std::string::npos) {
            tile_data["material"] = "dirt"; // sand texture not loaded; use dirt as fallback
        } else if (biome.find("grass") != std::string::npos || biome.find("steppe") != std::string::npos ||
                   biome.find("forest") != std::string::npos || biome.find("jungle") != std::string::npos) {
            tile_data["material"] = "grass";
        } else {
            tile_data["material"] = "dirt";
        }


    }
}

bool QuadTreeNode::containsTile(int x, int y) const {
    return (x >= position.x && x < position.x + size &&
            y >= position.y && y < position.y + size);
}

QuadTreeNode* QuadTreeNode::getLeafNodeForTile(int x, int y) {
    // If this is a leaf node, return it
    if (type == NodeType::LEAF) {
        return this;
    }
    
    // For branch nodes, find the correct child node
    if (children.empty()) {
        createChildren();
    }
    
    for (const auto& child : children) {
        if (child->containsTile(x, y)) {
            return child->getLeafNodeForTile(x, y);
        }
    }
    
    return nullptr;
}

QuadTree::QuadTree(int world_width, int world_height) 
    : world_width_(world_width), world_height_(world_height), max_depth_(8) {
    
    // Create root node
    root_ = std::make_unique<QuadTreeNode>(Point2f(0.0f, 0.0f), 
                                          static_cast<float>(world_width_), NodeType::ROOT);
}

std::unordered_map<std::string, std::string> QuadTree::getTileData(int x, int y) const {
    if (!root_) return {};
    
    auto* leaf_node = root_->getLeafNodeForTile(x, y);
    if (leaf_node && leaf_node->type == NodeType::LEAF) {
        return leaf_node->tile_data;
    }
    
    // Return empty tile data if not found
    return {};
}

std::vector<std::pair<Point2f, std::unordered_map<std::string, std::string>>> 
QuadTree::generateWorldSection(const Point2f& player_pos, float view_distance) {
    std::vector<std::pair<Point2f, std::unordered_map<std::string, std::string>>> results;
    
    if (!root_) return results;
    
    // Generate a section around the player
    generateSection(root_.get(), player_pos, view_distance, results);
    
    return results;
}

void QuadTree::generateSection(QuadTreeNode* node, const Point2f& player_pos, 
                              float view_distance, std::vector<std::pair<Point2f, std::unordered_map<std::string, std::string>>>& results) {
    if (!node) return;
    
    // Calculate distance from center of node to player
    Point2f node_center(node->position.x + node->size / 2.0f, 
                       node->position.y + node->size / 2.0f);
    float dx = node_center.x - player_pos.x;
    float dy = node_center.y - player_pos.y;
    float distance = std::sqrt(dx * dx + dy * dy);
    
    // Only generate if within view distance
    if (distance > view_distance) {
        return;
    }
    
    // If this is a leaf node and close enough, add it to results
    if (node->type == NodeType::LEAF) {
        results.push_back({node->position, node->tile_data});
    } else {
        // For branch nodes, recursively check children
        if (node->children.empty()) {
            node->createChildren();
        }
        
        for (const auto& child : node->children) {
            generateSection(child.get(), player_pos, view_distance, results);
        }
    }
}

} // namespace nitrogen