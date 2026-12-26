#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include "init_system/types.hpp"

namespace nitrogen {

// Entity base class matching Python's entities list
enum class EntityType {
    CHARHANDS = 0,   // Hands
    CHARHEAD = 1,    // Head
    CHARLEGS = 2     // Legs
};

class PlayerEntity;

// Entity system for managing game objects
class EntitySystem {
public:
    using EntityId = int32_t;

    struct EntityData {
        EntityId id;
        std::string type_name;
        Point2f position;
        float scale_x = 1.0f, scale_y = 1.0f;
        std::unordered_map<std::string, float> properties;
        bool is_alive = true;
    };

    EntitySystem(float world_width, float world_height);
    ~EntitySystem() = default;

    // Core operations
    void AddEntity(EntityData&& data);
    void RemoveEntity(EntityId id);
    EntityData* GetEntity(EntityId id) { return &entities_.at(id); }
    const EntityData* GetEntity(EntityId id) const { 
        auto it = entities_.find(id); 
        return it != entities_.end() ? &it->second : nullptr; 
    }

    // Player management
    void SpawnPlayer(const Point2f& position, const std::string& spawn_key);
    PlayerEntity* GetPlayer();

    // Inventory system
    void EquipItem(int slot, const std::string& item_name);
    std::pair<std::string, int> GetEquippedItem(int slot) const;

private:
    float world_width_;
    float world_height_;
    std::unordered_map<EntityId, EntityData> entities_;
    EntityId next_id_ = 0;
};

// Player entity with inventory and tools
class PlayerEntity {
public:
    struct Stats {
        float health = 100.0f;
        float food_level = 50.0f;   // Matches Python's nutrition system
        std::vector<float> nutrients = {0, 0, 0, 0, 0, 0};  // water, carbs, protein, fat, vitamins, minerals
    };

    PlayerEntity(float world_width, float world_height);
    ~PlayerEntity() = default;

    // Movement
    void MoveTo(const Point2f& target);
    void UpdatePhysics(float dt);

    // Actions
    bool UseTool(const std::string& tool_name);
    bool HarvestPlant(const std::string& plant_type);

private:
    float movement_speed_ = 5.0f;
};

} // namespace nitrogen
