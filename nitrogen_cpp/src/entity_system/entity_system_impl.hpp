#pragma once

#include "entity_system/entity_system.hpp"

namespace nitrogen {

// Entity system implementation details

class PlayerEntity {
public:
    struct Stats {
        float health = 100.0f;
        float food_level = 50.0f;
        std::vector<float> nutrients = {0, 0, 0, 0, 0, 0};
    };
    
    PlayerEntity(EntitySystem& entity_system);
    ~PlayerEntity() = default;
    
    void MoveTo(const Point2f& target) {}
    void UpdatePhysics(float dt) {}
    bool UseTool(const std::string& tool_name) { return true; }
    bool HarvestPlant(const std::string& plant_type) { return true; }
};

} // namespace nitrogen
