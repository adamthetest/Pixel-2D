#include "Camera.h"
#include "../core/Constants.h"
#include <algorithm>
#include <spdlog/spdlog.h>

namespace PixelWell {

Camera::Camera() : position(0.0f), targetPosition(0.0f), velocity(0.0f) {
}

void Camera::update(float deltaTime) {
    // Smooth camera movement with deadzone - only horizontal following
    glm::vec2 offset = targetPosition - position;
    
    // Apply deadzone only to X axis (horizontal)
    if (std::abs(offset.x) < DEADZONE_X) offset.x = 0.0f;
    offset.y = 0.0f; // Never follow vertically
    
    // Smooth interpolation
    velocity = offset * SMOOTH_FACTOR;
    position += velocity * deltaTime * FOLLOW_SPEED;
    
    // Keep camera within world bounds - only constrain X axis
    // Allow camera to move freely horizontally within the tilemap bounds
    float worldWidth = 50 * 16; // 50 tiles * 16 pixels per tile
    position.x = std::max(0.0f, std::min(position.x, worldWidth - LOGICAL_W));
    position.y = 0.0f; // Always stay at top of world
}

void Camera::followTarget(glm::vec2 targetPosition) {
    // Center the player on screen horizontally
    float targetCameraX = targetPosition.x - (LOGICAL_W / 2.0f);
    this->targetPosition = glm::vec2(targetCameraX, 0.0f);
}

glm::vec2 Camera::worldToScreen(glm::vec2 worldPos) const {
    return worldPos - position;
}

glm::vec2 Camera::screenToWorld(glm::vec2 screenPos) const {
    return screenPos + position;
}

} // namespace PixelWell
