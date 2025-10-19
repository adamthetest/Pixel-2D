#pragma once

#include <glm/glm.hpp>

namespace PixelWell {

class Camera {
public:
    Camera();
    
    void update(float deltaTime);
    void followTarget(glm::vec2 targetPosition);
    
    glm::vec2 getPosition() const { return position; }
    glm::vec2 getTargetPosition() const { return targetPosition; }
    
    // Convert world coordinates to screen coordinates
    glm::vec2 worldToScreen(glm::vec2 worldPos) const;
    glm::vec2 screenToWorld(glm::vec2 screenPos) const;
    
private:
    glm::vec2 position;
    glm::vec2 targetPosition;
    glm::vec2 velocity;
    
    // Camera settings
    static constexpr float FOLLOW_SPEED = 5.0f;
    static constexpr float SMOOTH_FACTOR = 0.1f;
    static constexpr float DEADZONE_X = 60.0f;  // Larger deadzone for horizontal following
    static constexpr float DEADZONE_Y = 0.0f;   // No vertical deadzone needed
};

} // namespace PixelWell
