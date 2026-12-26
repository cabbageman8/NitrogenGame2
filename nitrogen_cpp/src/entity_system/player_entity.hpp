#pragma once

#include "init_system/types.hpp"

namespace nitrogen {

class EntitySystem;

// Player entity with inventory and tools
class PlayerEntity {
public:
    struct Stats {
        float health = 100.0f;
        float food_level = 50.0f;
        std::vector<float> nutrients = {0, 0, 0, 0, 0, 0};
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
