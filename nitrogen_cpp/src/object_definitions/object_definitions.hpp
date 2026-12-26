#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include "init_system/types.hpp"

namespace nitrogen {

// Data-driven object definitions similar to Python objects.py format
// Instance data is populated from data/objects.dat
// TODO: Create a utility for loading this data from the file on startup
struct PlantDefinition {
    std::string name;
    std::string alias;
    std::optional<std::string> drops;      // Item dropped when harvested
    std::optional<std::string> sheds;      // What it can shed
    std::vector<std::string> substrate;    // Compatible ground materials
    
    // Environmental requirements (matching Python's moisture/temp/salinity)
    float moisture_min = 0.0f, moisture_max = 100.0f;
    float temperature_min = 0.0f, temperature_max = 35.0f;
    float salinity_min = 0.0f, salinity_max = 100.0f;
    std::string lightlevel = "high";       // high, medium, low
    
    // Model and rendering properties
    std::string model_type = "singleshrub"; // singleobj, doubleshrub, singleshrub
    int size = 1;
    float height = 0.0f;
    
    // Growth stages (becomes field stores next stage name)
    std::optional<std::string> becomes;
    
    // Flags
    std::vector<std::string> flags;        // plant, native, flip, etc.
};

struct ObjectDefinition {
    std::string name;
    std::string alias;
    std::optional<std::string> description;
    bool is_collectable = true;
};

struct CraftingRecipe {
    std::vector<std::pair<std::string, int>> inputs;  // Material -> quantity
    std::string output;
    int output_quantity = 1;
};

struct ItemDefinition {
    std::string name;
    std::string alias;
    std::optional<std::string> description;
    bool is_tool = false;
    float durability = 0.0f;
};

struct FoodDefinition {
    std::string name;
    std::string alias;
    std::optional<std::string> description;
    // Nutrition system: water, carbohydrates, protein, fattyacid, vitamins, minerals
    int nutrients[6] = {0};  // 0-5 corresponds to nutrition types in Python
};

struct TileDefinition {
    std::string name;
    std::string alias;
    std::optional<std::string> description;
    int texture_slot = 0;
};

// Main object definitions manager
class ObjectDefinitions {
public:
    static constexpr int NUM_NUTRIENTS = 6;  // water, carbs, protein, fat, vitamins, minerals
    
    ObjectDefinitions();
    ~ObjectDefinitions() = default;
    
    // Initialize from JSON/data files (or hardcode defaults)
    void Initialize();
    
    // Accessors
    const PlantDefinition* GetPlant(const std::string& name) const;
    const CraftingRecipe* GetCraftingRecipe(const std::string& recipe_name) const;
    const ItemDefinition* GetItem(const std::string& name) const;
    const FoodDefinition* GetFood(const std::string& name) const;
    const TileDefinition* GetTile(const std::string& name) const;
    
    // Utility functions
    static std::string GetAlias(const std::string& name, const ObjectDefinitions& defs);
    
private:
    std::unordered_map<std::string, PlantDefinition> plants_;
    std::unordered_map<std::string, CraftingRecipe> recipes_;
    std::unordered_map<std::string, ItemDefinition> items_;
    std::unordered_map<std::string, FoodDefinition> foods_;
    std::unordered_map<std::string, TileDefinition> tiles_;
};

// Substrate compatibility checking (for plant placement validation)
class SubstrateCompatibility {
public:
    static bool IsCompatible(const PlantDefinition& plant, 
                            const std::vector<std::string>& current_materials);
    static float CalculateGrowthRate(const PlantDefinition& plant,
                                     const ClimateSystem& climate);
};

} // namespace nitrogen
