#include "entity_system/entity_system.hpp"

namespace nitrogen {

EntitySystem::EntitySystem(float world_width, float world_height)
    : world_width_(world_width), world_height_(world_height) {}

void EntitySystem::AddEntity(EntityData&& data) {
    if (data.id == 0) {
        data.id = next_id_++;
    }
    entities_.emplace(data.id, std::move(data));
}

void EntitySystem::RemoveEntity(EntityId id) {
    entities_.erase(id);
}

void EntitySystem::SpawnPlayer(const Point2f& position, const std::string& spawn_key) {
    // Player spawns at given position
}

PlayerEntity* EntitySystem::GetPlayer() {
    return nullptr;
}

void EntitySystem::EquipItem(int slot, const std::string& item_name) {}
std::pair<std::string, int> EntitySystem::GetEquippedItem(int slot) const {
    return {"", 0};
}

} // namespace nitrogen
