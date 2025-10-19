#pragma once

#include <glm/glm.hpp>
#include <entt/entt.hpp>

namespace PixelWell {

struct Position {
    glm::vec2 pos;
    glm::vec2 prevPos;
};

struct Velocity {
    glm::vec2 vel;
};

struct Player {
    bool onGround = false;
    bool facingRight = true;
    float jumpTime = 0.0f;
    float coyoteTime = 0.0f;
};

struct Collider {
    glm::vec2 size;
    bool isTrigger = false;
};

class PlayerSystem {
public:
    PlayerSystem(entt::registry& registry);
    
    void update(float deltaTime);
    void handleInput(const class InputManager& input);
    void handleToolInput(const class InputManager& input, class ToolSystem& toolSystem);
    void setTilemap(const class Tilemap* tilemap) { this->tilemap = tilemap; }
    
    entt::entity createPlayer(glm::vec2 position);
    
private:
    entt::registry& registry;
    entt::entity playerEntity = entt::null;
    const class Tilemap* tilemap = nullptr;
    
    // Physics constants
    static constexpr float GRAVITY = 800.0f;
    static constexpr float JUMP_FORCE = -400.0f;
    static constexpr float MOVE_SPEED = 200.0f;
    static constexpr float COYOTE_TIME = 0.1f;
    static constexpr float JUMP_BUFFER_TIME = 0.1f;
    
    float jumpBufferTime = 0.0f;
};

} // namespace PixelWell
