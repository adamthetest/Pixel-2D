#include "ToolSystem.h"
#include "InteractiveSystem.h"  // For Interactive component
#include "PlayerSystem.h"  // For Position and Collider components
#include "../core/Constants.h"
#include <spdlog/spdlog.h>
#include <algorithm>

namespace PixelWell {

ToolSystem::ToolSystem(entt::registry& registry) : registry(registry) {
}

void ToolSystem::giveTool(entt::entity entity, ToolType toolType) {
    if (!registry.all_of<ToolInventory>(entity)) {
        registry.emplace<ToolInventory>(entity);
    }
    
    auto& inventory = registry.get<ToolInventory>(entity);
    
    // Check if tool already exists
    if (std::find(inventory.tools.begin(), inventory.tools.end(), toolType) != inventory.tools.end()) {
        spdlog::debug("Player already has tool: {}", static_cast<int>(toolType));
        return;
    }
    
    // Add tool if inventory has space
    if (inventory.tools.size() < inventory.maxTools) {
        inventory.tools.push_back(toolType);
        spdlog::info("Gave tool {} to player", static_cast<int>(toolType));
    } else {
        spdlog::warn("Tool inventory full, cannot add tool {}", static_cast<int>(toolType));
    }
}

void ToolSystem::selectNextTool(entt::entity entity) {
    if (!registry.all_of<ToolInventory>(entity)) return;
    
    auto& inventory = registry.get<ToolInventory>(entity);
    if (inventory.tools.empty()) return;
    
    inventory.selectedTool = (inventory.selectedTool + 1) % inventory.tools.size();
    spdlog::debug("Selected tool: {}", static_cast<int>(inventory.tools[inventory.selectedTool]));
}

void ToolSystem::selectPreviousTool(entt::entity entity) {
    if (!registry.all_of<ToolInventory>(entity)) return;
    
    auto& inventory = registry.get<ToolInventory>(entity);
    if (inventory.tools.empty()) return;
    
    inventory.selectedTool = (inventory.selectedTool - 1 + inventory.tools.size()) % inventory.tools.size();
    spdlog::debug("Selected tool: {}", static_cast<int>(inventory.tools[inventory.selectedTool]));
}

void ToolSystem::useTool(entt::entity entity, glm::vec2 direction) {
    if (!registry.all_of<ToolInventory>(entity)) return;
    
    auto& inventory = registry.get<ToolInventory>(entity);
    if (inventory.tools.empty()) return;
    
    ToolType currentTool = inventory.tools[inventory.selectedTool];
    
    // Create tool effect entity
    auto& pos = registry.get<Position>(entity);
    createToolEffect(entity, currentTool, pos.pos + direction * 20.0f);
    
    // Check for interactions with interactive objects
    auto interactiveView = registry.view<Position, Collider, Interactive>();
    for (auto interactiveEntity : interactiveView) {
        auto& interactivePos = interactiveView.get<Position>(interactiveEntity);
        auto& interactiveCollider = interactiveView.get<Collider>(interactiveEntity);
        
        // Check if tool effect hits interactive object
        glm::vec2 toolEffectPos = pos.pos + direction * 20.0f;
        if (checkToolCollision(interactiveEntity, toolEffectPos)) {
            applyToolEffect(interactiveEntity, currentTool);
        }
    }
    
    spdlog::debug("Used tool {} in direction ({}, {})", 
                  static_cast<int>(currentTool), direction.x, direction.y);
}

void ToolSystem::applyToolEffect(entt::entity target, ToolType toolType) {
    if (!registry.all_of<ToolEffect>(target)) return;
    
    auto& effect = registry.get<ToolEffect>(target);
    
    // Check if tool matches requirement
    if (effect.requiredTool != toolType && effect.requiredTool != ToolType::None) {
        spdlog::debug("Tool {} does not match required tool {}", 
                      static_cast<int>(toolType), static_cast<int>(effect.requiredTool));
        return;
    }
    
    // Apply effect based on type
    if (effect.effectType == "destroy") {
        registry.destroy(target);
        spdlog::info("Destroyed entity with tool {}", static_cast<int>(toolType));
    } else if (effect.effectType == "activate") {
        effect.activated = !effect.activated;
        spdlog::info("Activated entity with tool {}", static_cast<int>(toolType));
    } else if (effect.effectType == "move") {
        // Move entity (placeholder for now)
        spdlog::info("Moved entity with tool {}", static_cast<int>(toolType));
    }
}

void ToolSystem::update(float deltaTime) {
    // Update tool cooldowns
    auto view = registry.view<Tool>();
    for (auto entity : view) {
        auto& tool = view.get<Tool>(entity);
        if (tool.cooldown > 0.0f) {
            tool.cooldown -= deltaTime;
        }
    }
}

ToolType ToolSystem::getCurrentTool(entt::entity entity) const {
    if (!registry.all_of<ToolInventory>(entity)) return ToolType::None;
    
    const auto& inventory = registry.get<ToolInventory>(entity);
    if (inventory.tools.empty()) return ToolType::None;
    
    return inventory.tools[inventory.selectedTool];
}

int ToolSystem::getToolCount(entt::entity entity) const {
    if (!registry.all_of<ToolInventory>(entity)) return 0;
    
    const auto& inventory = registry.get<ToolInventory>(entity);
    return inventory.tools.size();
}

Tool ToolSystem::createTool(ToolType type) {
    Tool tool;
    tool.type = type;
    
    switch (type) {
        case ToolType::Wand:
            tool.name = "Wand";
            tool.maxCooldown = 0.5f;
            break;
        case ToolType::Bomb:
            tool.name = "Bomb";
            tool.maxCooldown = 2.0f;
            tool.uses = 5;
            break;
        case ToolType::Disc:
            tool.name = "Disc";
            tool.maxCooldown = 1.0f;
            break;
        case ToolType::Flute:
            tool.name = "Flute";
            tool.maxCooldown = 0.3f;
            break;
        default:
            tool.name = "Unknown";
            break;
    }
    
    return tool;
}

void ToolSystem::createToolEffect(entt::entity entity, ToolType toolType, glm::vec2 position) {
    auto effectEntity = registry.create();
    
    // Add position component
    Position pos;
    pos.pos = position;
    registry.emplace<Position>(effectEntity, pos);
    
    // Add tool effect component
    ToolEffect effect;
    effect.requiredTool = toolType;
    
    switch (toolType) {
        case ToolType::Wand:
            effect.effectType = "activate";
            break;
        case ToolType::Bomb:
            effect.effectType = "destroy";
            break;
        case ToolType::Disc:
            effect.effectType = "move";
            break;
        case ToolType::Flute:
            effect.effectType = "activate";
            break;
        default:
            effect.effectType = "activate";
            break;
    }
    
    registry.emplace<ToolEffect>(effectEntity, effect);
    
    // Add visual component (simple rectangle for now)
    Collider collider;
    collider.size = glm::vec2(8.0f, 8.0f);
    registry.emplace<Collider>(effectEntity, collider);
}

bool ToolSystem::checkToolCollision(entt::entity objectEntity, glm::vec2 toolPosition) const {
    if (!registry.all_of<Position, Collider>(objectEntity)) return false;
    
    auto& objectPos = registry.get<Position>(objectEntity);
    auto& objectCollider = registry.get<Collider>(objectEntity);
    
    // Simple point-in-rectangle check
    return (toolPosition.x >= objectPos.pos.x &&
            toolPosition.x <= objectPos.pos.x + objectCollider.size.x &&
            toolPosition.y >= objectPos.pos.y &&
            toolPosition.y <= objectPos.pos.y + objectCollider.size.y);
}

} // namespace PixelWell
