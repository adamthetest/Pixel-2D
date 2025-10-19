#include "PlayerSystem.h"
#include "ToolSystem.h"
#include "Tilemap.h"
#include "../input/InputManager.h"
#include "../core/Constants.h"
#include <spdlog/spdlog.h>
#include <cmath>

namespace PixelWell {

PlayerSystem::PlayerSystem(entt::registry& registry) : registry(registry) {
}

entt::entity PlayerSystem::createPlayer(glm::vec2 position) {
    playerEntity = registry.create();
    
    registry.emplace<Position>(playerEntity, Position{position, position});
    registry.emplace<Velocity>(playerEntity, Velocity{glm::vec2(0.0f)});
    registry.emplace<Player>(playerEntity, Player{});
    registry.emplace<Collider>(playerEntity, Collider{glm::vec2(16.0f, 24.0f)});
    
    spdlog::info("Created player at position ({}, {})", position.x, position.y);
    return playerEntity;
}

void PlayerSystem::update(float deltaTime) {
    if (playerEntity == entt::null) return;
    
    auto& pos = registry.get<Position>(playerEntity);
    auto& vel = registry.get<Velocity>(playerEntity);
    auto& player = registry.get<Player>(playerEntity);
    auto& collider = registry.get<Collider>(playerEntity);
    
    // Store previous position for collision detection
    pos.prevPos = pos.pos;
    
    // Apply gravity
    if (!player.onGround) {
        vel.vel.y += GRAVITY * deltaTime;
    }
    
    // Update coyote time
    if (player.onGround) {
        player.coyoteTime = COYOTE_TIME;
    } else {
        player.coyoteTime -= deltaTime;
    }
    
    // Update jump buffer
    if (jumpBufferTime > 0.0f) {
        jumpBufferTime -= deltaTime;
    }
    
    // Apply velocity to position
    glm::vec2 newPos = pos.pos + vel.vel * deltaTime;
    
    // Check horizontal collision
    glm::vec2 horizontalPos = glm::vec2(newPos.x, pos.pos.y);
    if (tilemap && tilemap->checkCollision(horizontalPos, collider.size)) {
        // Try to resolve collision by moving back pixel by pixel
        float step = vel.vel.x > 0 ? -1.0f : 1.0f;
        while (tilemap->checkCollision(horizontalPos, collider.size) && std::abs(horizontalPos.x - pos.pos.x) < 16.0f) {
            horizontalPos.x += step;
        }
        pos.pos.x = horizontalPos.x;
        vel.vel.x = 0.0f;
    } else {
        pos.pos.x = newPos.x;
    }
    
    // Check vertical collision
    glm::vec2 verticalPos = glm::vec2(pos.pos.x, newPos.y);
    if (tilemap && tilemap->checkCollision(verticalPos, collider.size)) {
        if (vel.vel.y > 0.0f) {
            // Landing on ground - try to resolve collision
            float step = -1.0f;
            while (tilemap->checkCollision(verticalPos, collider.size) && std::abs(verticalPos.y - pos.pos.y) < 16.0f) {
                verticalPos.y += step;
            }
            pos.pos.y = verticalPos.y;
            player.onGround = true;
            vel.vel.y = 0.0f;
        } else {
            // Hit ceiling
            vel.vel.y = 0.0f;
        }
    } else {
        pos.pos.y = newPos.y;
        player.onGround = false;
    }
    
    // Keep player in world bounds (not screen bounds)
    if (pos.pos.x < 0.0f) pos.pos.x = 0.0f;
    // Allow player to move within world bounds - camera will center them
    float worldWidth = 50 * 16; // 50 tiles * 16 pixels per tile
    if (pos.pos.x > worldWidth - collider.size.x) pos.pos.x = worldWidth - collider.size.x;
}

void PlayerSystem::handleInput(const InputManager& input) {
    if (playerEntity == entt::null) return;
    
    auto& vel = registry.get<Velocity>(playerEntity);
    auto& player = registry.get<Player>(playerEntity);
    
    // Horizontal movement
    vel.vel.x = 0.0f;
    if (input.isActionPressed(Action::MoveLeft)) {
        vel.vel.x = -MOVE_SPEED;
        player.facingRight = false;
    }
    if (input.isActionPressed(Action::MoveRight)) {
        vel.vel.x = MOVE_SPEED;
        player.facingRight = true;
    }
    
    // Jumping
    if (input.isActionJustPressed(Action::Jump)) {
        jumpBufferTime = JUMP_BUFFER_TIME;
    }
    
    // Check if we can jump (on ground or within coyote time)
    if (jumpBufferTime > 0.0f && (player.onGround || player.coyoteTime > 0.0f)) {
        vel.vel.y = JUMP_FORCE;
        jumpBufferTime = 0.0f;
        player.coyoteTime = 0.0f;
        player.onGround = false;
        spdlog::debug("Player jumped");
    }
}

void PlayerSystem::handleToolInput(const InputManager& input, ToolSystem& toolSystem) {
    if (playerEntity == entt::null) return;
    
    // Tool selection
    if (input.isToolNextPressed()) {
        toolSystem.selectNextTool(playerEntity);
    }
    if (input.isToolPrevPressed()) {
        toolSystem.selectPreviousTool(playerEntity);
    }
    
    // Tool usage
    if (input.isToolUsePressed()) {
        auto& player = registry.get<Player>(playerEntity);
        glm::vec2 direction = player.facingRight ? glm::vec2(1.0f, 0.0f) : glm::vec2(-1.0f, 0.0f);
        toolSystem.useTool(playerEntity, direction);
    }
}

} // namespace PixelWell
