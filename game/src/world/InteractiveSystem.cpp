#include "InteractiveSystem.h"
#include "ToolSystem.h"  // For ToolType definition
#include "PlayerSystem.h"
#include "../core/Constants.h"
#include <spdlog/spdlog.h>
#include <algorithm>
#include <cmath>

namespace PixelWell {

InteractiveSystem::InteractiveSystem(entt::registry& registry) : registry(registry) {
}

entt::entity InteractiveSystem::createDoor(glm::vec2 position, glm::vec2 size, DoorType type) {
    auto entity = registry.create();
    
    // Add position and collider components
    Position pos;
    pos.pos = position;
    registry.emplace<Position>(entity, pos);
    
    Collider collider;
    collider.size = size;
    registry.emplace<Collider>(entity, collider);
    
    // Add door component
    Door door;
    door.type = type;
    door.closedPosition = position;
    door.openPosition = position;
    
    // Set open position based on door type
    switch (type) {
        case DoorType::Sliding:
            door.openPosition.x += size.x;  // Slide right
            break;
        case DoorType::Rising:
            door.openPosition.y -= size.y;  // Move up
            break;
        case DoorType::Swinging:
            door.openPosition = position;  // Stay in place, rotate instead
            break;
        case DoorType::Disappearing:
            door.openPosition = position;  // Stay in place, fade instead
            break;
    }
    
    door.size = size;
    registry.emplace<Door>(entity, door);
    
    // Add interactive component
    Interactive interactive;
    interactive.objectType = "door";
    interactive.activationMethod = "tool";
    interactive.requiredTool = ToolType::None;  // Initialize here
    registry.emplace<Interactive>(entity, interactive);
    
    spdlog::info("Created {} door at position ({}, {})", 
                 static_cast<int>(type), position.x, position.y);
    
    return entity;
}

entt::entity InteractiveSystem::createTrigger(glm::vec2 position, glm::vec2 size, TriggerType type) {
    auto entity = registry.create();
    
    // Add position and collider components
    Position pos;
    pos.pos = position;
    registry.emplace<Position>(entity, pos);
    
    Collider collider;
    collider.size = size;
    collider.isTrigger = true;  // Triggers don't block movement
    registry.emplace<Collider>(entity, collider);
    
    // Add trigger component
    Trigger trigger;
    trigger.type = type;
    registry.emplace<Trigger>(entity, trigger);
    
    // Add interactive component
    Interactive interactive;
    interactive.objectType = "trigger";
    interactive.activationMethod = (type == TriggerType::PressurePlate) ? "pressure" : "proximity";
    interactive.requiredTool = ToolType::None;  // Initialize here
    registry.emplace<Interactive>(entity, interactive);
    
    spdlog::info("Created {} trigger at position ({}, {})", 
                 static_cast<int>(type), position.x, position.y);
    
    return entity;
}

entt::entity InteractiveSystem::createInteractiveObject(glm::vec2 position, glm::vec2 size, const std::string& objectType) {
    auto entity = registry.create();
    
    // Add position and collider components
    Position pos;
    pos.pos = position;
    registry.emplace<Position>(entity, pos);
    
    Collider collider;
    collider.size = size;
    registry.emplace<Collider>(entity, collider);
    
    // Add interactive component
    Interactive interactive;
    interactive.objectType = objectType;
    interactive.requiredTool = ToolType::None;  // Initialize here
    registry.emplace<Interactive>(entity, interactive);
    
    spdlog::info("Created interactive {} at position ({}, {})", 
                 objectType, position.x, position.y);
    
    return entity;
}

void InteractiveSystem::openDoor(entt::entity doorEntity) {
    if (!registry.all_of<Door>(doorEntity)) return;
    
    auto& door = registry.get<Door>(doorEntity);
    if (door.isOpen) return;
    
    door.isOpening = true;
    door.isClosing = false;
    
    spdlog::debug("Opening door");
}

void InteractiveSystem::closeDoor(entt::entity doorEntity) {
    if (!registry.all_of<Door>(doorEntity)) return;
    
    auto& door = registry.get<Door>(doorEntity);
    if (!door.isOpen) return;
    
    door.isClosing = true;
    door.isOpening = false;
    
    spdlog::debug("Closing door");
}

void InteractiveSystem::toggleDoor(entt::entity doorEntity) {
    if (!registry.all_of<Door>(doorEntity)) return;
    
    auto& door = registry.get<Door>(doorEntity);
    if (door.isOpen) {
        closeDoor(doorEntity);
    } else {
        openDoor(doorEntity);
    }
}

void InteractiveSystem::connectTriggerToObject(entt::entity triggerEntity, entt::entity targetEntity) {
    if (!registry.all_of<Trigger>(triggerEntity)) return;
    
    auto& trigger = registry.get<Trigger>(triggerEntity);
    trigger.connectedObjects.push_back(targetEntity);
    
    spdlog::debug("Connected trigger to object");
}

void InteractiveSystem::activateTrigger(entt::entity triggerEntity) {
    if (!registry.all_of<Trigger>(triggerEntity)) return;
    
    auto& trigger = registry.get<Trigger>(triggerEntity);
    trigger.isActive = true;
    
    // Activate connected objects
    for (auto targetEntity : trigger.connectedObjects) {
        if (registry.all_of<Door>(targetEntity)) {
            toggleDoor(targetEntity);
        }
    }
    
    spdlog::debug("Activated trigger");
}

void InteractiveSystem::deactivateTrigger(entt::entity triggerEntity) {
    if (!registry.all_of<Trigger>(triggerEntity)) return;
    
    auto& trigger = registry.get<Trigger>(triggerEntity);
    trigger.isActive = false;
    
    spdlog::debug("Deactivated trigger");
}

void InteractiveSystem::setRequiredTool(entt::entity objectEntity, ToolType toolType) {
    if (!registry.all_of<Interactive>(objectEntity)) return;
    
    auto& interactive = registry.get<Interactive>(objectEntity);
    interactive.requiredTool = toolType;
    
    spdlog::debug("Set required tool {} for object", static_cast<int>(toolType));
}

void InteractiveSystem::setActivationMethod(entt::entity objectEntity, const std::string& method) {
    if (!registry.all_of<Interactive>(objectEntity)) return;
    
    auto& interactive = registry.get<Interactive>(objectEntity);
    interactive.activationMethod = method;
    
    spdlog::debug("Set activation method {} for object", method);
}

void InteractiveSystem::addEvent(entt::entity entity, const std::string& eventType, const std::string& action, const std::string& target) {
    auto eventEntity = registry.create();
    
    Event event;
    event.eventType = eventType;
    event.action = action;
    event.target = target;
    registry.emplace<Event>(eventEntity, event);
    
    spdlog::debug("Added event {} -> {} for entity", eventType, action);
}

void InteractiveSystem::triggerEvent(entt::entity entity, const std::string& eventType) {
    auto eventView = registry.view<Event>();
    for (auto eventEntity : eventView) {
        auto& event = eventView.get<Event>(eventEntity);
        if (event.eventType == eventType) {
            event.triggered = true;
            processEvents(eventEntity);
        }
    }
}

void InteractiveSystem::update(float deltaTime) {
    updateDoors(deltaTime);
    updateTriggers(deltaTime);
    updateInteractiveObjects(deltaTime);
}

void InteractiveSystem::handleToolInteraction(entt::entity objectEntity, ToolType toolType) {
    if (!registry.all_of<Interactive>(objectEntity)) return;
    
    auto& interactive = registry.get<Interactive>(objectEntity);
    
    // Check if tool matches requirement
    if (interactive.requiredTool != ToolType::None && interactive.requiredTool != toolType) {
        spdlog::debug("Tool {} does not match required tool {}", 
                      static_cast<int>(toolType), static_cast<int>(interactive.requiredTool));
        return;
    }
    
    // Activate object
    interactive.activated = !interactive.activated;
    
    // Handle different object types
    if (interactive.objectType == "door" && registry.all_of<Door>(objectEntity)) {
        toggleDoor(objectEntity);
    }
    
    spdlog::debug("Tool interaction: {} with {}", 
                  static_cast<int>(toolType), interactive.objectType);
}

void InteractiveSystem::handlePlayerInteraction(entt::entity playerEntity, entt::entity objectEntity) {
    if (!registry.all_of<Interactive>(objectEntity)) return;
    
    auto& interactive = registry.get<Interactive>(objectEntity);
    
    if (interactive.activationMethod == "pressure") {
        interactive.activated = true;
        interactive.activationTime = 0.0f;
        
        // Handle pressure plate activation
        if (registry.all_of<Trigger>(objectEntity)) {
            activateTrigger(objectEntity);
        }
    }
    
    spdlog::debug("Player interaction with {}", interactive.objectType);
}

bool InteractiveSystem::isDoorOpen(entt::entity doorEntity) const {
    if (!registry.all_of<Door>(doorEntity)) return false;
    
    const auto& door = registry.get<Door>(doorEntity);
    return door.isOpen;
}

bool InteractiveSystem::isTriggerActive(entt::entity triggerEntity) const {
    if (!registry.all_of<Trigger>(triggerEntity)) return false;
    
    const auto& trigger = registry.get<Trigger>(triggerEntity);
    return trigger.isActive;
}

bool InteractiveSystem::isObjectActivated(entt::entity objectEntity) const {
    if (!registry.all_of<Interactive>(objectEntity)) return false;
    
    const auto& interactive = registry.get<Interactive>(objectEntity);
    return interactive.activated;
}

void InteractiveSystem::updateDoors(float deltaTime) {
    auto doorView = registry.view<Door, Position>();
    for (auto entity : doorView) {
        auto& door = doorView.get<Door>(entity);
        auto& pos = doorView.get<Position>(entity);
        
        if (door.isOpening) {
            animateSlidingDoor(entity, deltaTime);
        } else if (door.isClosing) {
            // Reverse animation
            door.openProgress -= door.openSpeed * deltaTime;
            if (door.openProgress <= 0.0f) {
                door.openProgress = 0.0f;
                door.isClosing = false;
                door.isOpen = false;
                pos.pos = door.closedPosition;
            } else {
                pos.pos = glm::mix(door.openPosition, door.closedPosition, 1.0f - door.openProgress);
            }
        }
    }
}

void InteractiveSystem::updateTriggers(float deltaTime) {
    auto triggerView = registry.view<Trigger, Interactive>();
    for (auto entity : triggerView) {
        auto& trigger = triggerView.get<Trigger>(entity);
        auto& interactive = triggerView.get<Interactive>(entity);
        
        // Check for state changes
        if (trigger.isActive != trigger.wasActive) {
            trigger.wasActive = trigger.isActive;
            
            if (trigger.isActive) {
                triggerEvent(entity, "onActivate");
            } else {
                triggerEvent(entity, "onDeactivate");
            }
        }
        
        // Update activation time
        if (interactive.activated) {
            interactive.activationTime += deltaTime;
            if (interactive.activationTime >= interactive.maxActivationTime) {
                interactive.activated = false;
                interactive.activationTime = 0.0f;
                deactivateTrigger(entity);
            }
        }
    }
}

void InteractiveSystem::updateInteractiveObjects(float deltaTime) {
    // Update any other interactive objects
    auto interactiveView = registry.view<Interactive>();
    for (auto entity : interactiveView) {
        auto& interactive = interactiveView.get<Interactive>(entity);
        
        // Handle proximity activation
        if (interactive.activationMethod == "proximity") {
            // Check if player is nearby (simplified)
            auto playerView = registry.view<Position>();
            if (!playerView.empty()) {
                auto playerEntity = playerView.begin()[0];
                auto& playerPos = playerView.get<Position>(playerEntity);
                auto& objectPos = registry.get<Position>(entity);
                
                float distance = glm::length(playerPos.pos - objectPos.pos);
                if (distance <= interactive.activationRadius) {
                    interactive.activated = true;
                } else {
                    interactive.activated = false;
                }
            }
        }
    }
}

void InteractiveSystem::processEvents(entt::entity eventEntity) {
    auto& event = registry.get<Event>(eventEntity);
    
    if (event.action == "openDoor") {
        spdlog::debug("Event: Opening door");
    } else if (event.action == "closeDoor") {
        spdlog::debug("Event: Closing door");
    } else if (event.action == "playSound") {
        spdlog::debug("Event: Playing sound");
    }
    
    event.triggered = false;
}

void InteractiveSystem::animateSlidingDoor(entt::entity doorEntity, float deltaTime) {
    auto& door = registry.get<Door>(doorEntity);
    auto& pos = registry.get<Position>(doorEntity);
    
    door.openProgress += door.openSpeed * deltaTime;
    if (door.openProgress >= 1.0f) {
        door.openProgress = 1.0f;
        door.isOpening = false;
        door.isOpen = true;
        pos.pos = door.openPosition;
    } else {
        pos.pos = glm::mix(door.closedPosition, door.openPosition, door.openProgress);
    }
}

void InteractiveSystem::animateSwingingDoor(entt::entity doorEntity, float deltaTime) {
    // Placeholder for swinging door animation
    animateSlidingDoor(doorEntity, deltaTime);
}

void InteractiveSystem::animateRisingDoor(entt::entity doorEntity, float deltaTime) {
    // Placeholder for rising door animation
    animateSlidingDoor(doorEntity, deltaTime);
}

void InteractiveSystem::animateDisappearingDoor(entt::entity doorEntity, float deltaTime) {
    // Placeholder for disappearing door animation
    animateSlidingDoor(doorEntity, deltaTime);
}

bool InteractiveSystem::checkPlayerCollision(entt::entity playerEntity, entt::entity objectEntity) const {
    if (!registry.all_of<Position, Collider>(playerEntity)) return false;
    if (!registry.all_of<Position, Collider>(objectEntity)) return false;
    
    auto& playerPos = registry.get<Position>(playerEntity);
    auto& playerCollider = registry.get<Collider>(playerEntity);
    auto& objectPos = registry.get<Position>(objectEntity);
    auto& objectCollider = registry.get<Collider>(objectEntity);
    
    // Simple AABB collision check
    return (playerPos.pos.x < objectPos.pos.x + objectCollider.size.x &&
            playerPos.pos.x + playerCollider.size.x > objectPos.pos.x &&
            playerPos.pos.y < objectPos.pos.y + objectCollider.size.y &&
            playerPos.pos.y + playerCollider.size.y > objectPos.pos.y);
}

bool InteractiveSystem::checkToolCollision(entt::entity objectEntity, glm::vec2 toolPosition) const {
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
