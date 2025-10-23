#pragma once

#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <string>
#include <vector>
#include <functional>

// Forward declarations
namespace PixelWell {
    enum class ToolType;
    class ToolSystem;
    class PlayerSystem;
}

namespace PixelWell {

// Trigger types
enum class TriggerType {
    PressurePlate,    // Activated by player standing on it
    ToolTrigger,      // Activated by specific tool
    ProximityTrigger, // Activated when player is nearby
    Switch            // Toggle switch
};

// Door types
enum class DoorType {
    Sliding,          // Slides horizontally
    Swinging,         // Swings open/closed
    Rising,           // Moves up/down
    Disappearing      // Fades in/out
};

// Interactive object component
struct Interactive {
    bool activated = false;
    bool locked = false;
    std::string objectType;  // "door", "trigger", "switch", etc.
    std::string activationMethod;  // "tool", "pressure", "proximity"
    ToolType requiredTool;  // Will be set in constructor
    float activationRadius = 32.0f;
    float activationTime = 0.0f;
    float maxActivationTime = 2.0f;
};

// Door component
struct Door {
    DoorType type = DoorType::Sliding;
    bool isOpen = false;
    bool isOpening = false;
    bool isClosing = false;
    float openProgress = 0.0f;  // 0.0 = closed, 1.0 = open
    float openSpeed = 2.0f;
    glm::vec2 closedPosition;
    glm::vec2 openPosition;
    glm::vec2 size;
};

// Trigger component
struct Trigger {
    TriggerType type = TriggerType::PressurePlate;
    bool isActive = false;
    bool wasActive = false;  // For detecting state changes
    float activationDelay = 0.0f;
    float deactivationDelay = 0.0f;
    std::vector<entt::entity> connectedObjects;  // Objects this trigger affects
};

// Event component for scripting
struct Event {
    std::string eventType;  // "onActivate", "onDeactivate", "onOpen", "onClose"
    std::string action;     // "openDoor", "closeDoor", "spawnItem", "playSound"
    std::string target;     // Target object or parameter
    bool triggered = false;
};

class InteractiveSystem {
public:
    InteractiveSystem(entt::registry& registry);
    
    // Door management
    entt::entity createDoor(glm::vec2 position, glm::vec2 size, DoorType type = DoorType::Sliding);
    void openDoor(entt::entity doorEntity);
    void closeDoor(entt::entity doorEntity);
    void toggleDoor(entt::entity doorEntity);
    
    // Trigger management
    entt::entity createTrigger(glm::vec2 position, glm::vec2 size, TriggerType type = TriggerType::PressurePlate);
    void connectTriggerToObject(entt::entity triggerEntity, entt::entity targetEntity);
    void activateTrigger(entt::entity triggerEntity);
    void deactivateTrigger(entt::entity triggerEntity);
    
    // Interactive object management
    entt::entity createInteractiveObject(glm::vec2 position, glm::vec2 size, const std::string& objectType);
    void setRequiredTool(entt::entity objectEntity, ToolType toolType);
    void setActivationMethod(entt::entity objectEntity, const std::string& method);
    
    // Event system
    void addEvent(entt::entity entity, const std::string& eventType, const std::string& action, const std::string& target = "");
    void triggerEvent(entt::entity entity, const std::string& eventType);
    
    // Update and interaction
    void update(float deltaTime);
    void handleToolInteraction(entt::entity objectEntity, ToolType toolType);
    void handlePlayerInteraction(entt::entity playerEntity, entt::entity objectEntity);
    
    // Getters
    bool isDoorOpen(entt::entity doorEntity) const;
    bool isTriggerActive(entt::entity triggerEntity) const;
    bool isObjectActivated(entt::entity objectEntity) const;

private:
    entt::registry& registry;
    
    // Helper methods
    void updateDoors(float deltaTime);
    void updateTriggers(float deltaTime);
    void updateInteractiveObjects(float deltaTime);
    void processEvents(entt::entity entity);
    
    // Door animation helpers
    void animateSlidingDoor(entt::entity doorEntity, float deltaTime);
    void animateSwingingDoor(entt::entity doorEntity, float deltaTime);
    void animateRisingDoor(entt::entity doorEntity, float deltaTime);
    void animateDisappearingDoor(entt::entity doorEntity, float deltaTime);
    
    // Collision helpers
    bool checkPlayerCollision(entt::entity playerEntity, entt::entity objectEntity) const;
    bool checkToolCollision(entt::entity objectEntity, glm::vec2 toolPosition) const;
};

} // namespace PixelWell
