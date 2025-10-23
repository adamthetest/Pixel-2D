#pragma once

#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <string>

namespace PixelWell {

// Tool types
enum class ToolType {
    None,
    Wand,        // Basic interaction tool
    Bomb,        // Destroys blocks
    Disc,        // Thrown projectile
    Flute        // Triggers events
};

// Tool component
struct Tool {
    ToolType type = ToolType::None;
    std::string name;
    int uses = -1;  // -1 = unlimited uses
    float cooldown = 0.0f;
    float maxCooldown = 1.0f;
    bool active = false;
};

// Tool inventory component
struct ToolInventory {
    std::vector<ToolType> tools;
    int selectedTool = 0;
    int maxTools = 4;
};

// Tool effect component for entities that can be affected by tools
struct ToolEffect {
    ToolType requiredTool = ToolType::None;
    bool activated = false;
    std::string effectType;  // "destroy", "activate", "move", etc.
};

class ToolSystem {
public:
    ToolSystem(entt::registry& registry);
    
    // Tool management
    void giveTool(entt::entity entity, ToolType toolType);
    void selectNextTool(entt::entity entity);
    void selectPreviousTool(entt::entity entity);
    void useTool(entt::entity entity, glm::vec2 direction);
    
    // Tool effects
    void applyToolEffect(entt::entity target, ToolType toolType);
    
    // Update
    void update(float deltaTime);
    
    // Getters
    ToolType getCurrentTool(entt::entity entity) const;
    int getToolCount(entt::entity entity) const;

private:
    entt::registry& registry;
    
    // Tool creation helpers
    Tool createTool(ToolType type);
    void createToolEffect(entt::entity entity, ToolType toolType, glm::vec2 position);
    bool checkToolCollision(entt::entity objectEntity, glm::vec2 toolPosition) const;
};

} // namespace PixelWell
