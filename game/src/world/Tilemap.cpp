#include "Tilemap.h"
#include "../gfx/Camera.h"
#include "../core/Constants.h"
#include <SDL.h>
#include <spdlog/spdlog.h>

namespace PixelWell {

Tilemap::Tilemap(int width, int height, int tileSize) 
    : width(width), height(height), tileSize(tileSize) {
    tiles.resize(width * height, TileType::Empty);
    
    // Create ground at the bottom of the screen (LOGICAL_H - tileSize)
    int groundY = (LOGICAL_H / tileSize) - 1; // Bottom row of visible screen
    
    // Ground platform
    for (int x = 0; x < width; ++x) {
        setTile(x, groundY, TileType::Solid);
        setTile(x, groundY - 1, TileType::Solid);
    }
    
    // Some platforms above the ground
    for (int x = 5; x < 10; ++x) {
        setTile(x, groundY - 3, TileType::Platform);
    }
    
    for (int x = 15; x < 20; ++x) {
        setTile(x, groundY - 5, TileType::Platform);
    }
    
    spdlog::info("Created tilemap: {}x{} with tile size {}, ground at y={}", width, height, tileSize, groundY);
}

void Tilemap::setTile(int x, int y, TileType type) {
    if (!isValidPosition(x, y)) return;
    
    int index = getIndex(x, y);
    tiles[index] = type;
}

TileType Tilemap::getTile(int x, int y) const {
    if (!isValidPosition(x, y)) return TileType::Empty;
    
    int index = getIndex(x, y);
    return tiles[index];
}

bool Tilemap::isCollidable(int x, int y) const {
    TileType type = getTile(x, y);
    return type == TileType::Solid || type == TileType::Platform;
}

bool Tilemap::checkCollision(const glm::vec2& position, const glm::vec2& size) const {
    // Convert world position to tile coordinates
    int left = static_cast<int>(position.x / tileSize);
    int right = static_cast<int>((position.x + size.x) / tileSize);
    int top = static_cast<int>(position.y / tileSize);
    int bottom = static_cast<int>((position.y + size.y) / tileSize);
    
    // Check all tiles the entity overlaps
    for (int x = left; x <= right; ++x) {
        for (int y = top; y <= bottom; ++y) {
            if (isCollidable(x, y)) {
                return true;
            }
        }
    }
    
    return false;
}

void Tilemap::render(void* renderer, const Camera& camera) const {
    SDL_Renderer* sdlRenderer = static_cast<SDL_Renderer*>(renderer);
    
    // Calculate visible tile range
    glm::vec2 cameraPos = camera.getPosition();
    int startX = static_cast<int>(cameraPos.x / tileSize) - 1;
    int endX = static_cast<int>((cameraPos.x + LOGICAL_W) / tileSize) + 1;
    int startY = static_cast<int>(cameraPos.y / tileSize) - 1;
    int endY = static_cast<int>((cameraPos.y + LOGICAL_H) / tileSize) + 1;
    
    // Clamp to tilemap bounds
    startX = std::max(0, startX);
    endX = std::min(width - 1, endX);
    startY = std::max(0, startY);
    endY = std::min(height - 1, endY);
    
    for (int x = startX; x <= endX; ++x) {
        for (int y = startY; y <= endY; ++y) {
            TileType type = getTile(x, y);
            if (type == TileType::Empty) continue;
            
            // Convert tile position to screen position
            glm::vec2 tileWorldPos(x * tileSize, y * tileSize);
            glm::vec2 screenPos = camera.worldToScreen(tileWorldPos);
            
            SDL_Rect tileRect = {
                static_cast<int>(screenPos.x),
                static_cast<int>(screenPos.y),
                tileSize,
                tileSize
            };
            
            // Set color based on tile type
            switch (type) {
                case TileType::Solid:
                    SDL_SetRenderDrawColor(sdlRenderer, 128, 128, 128, 255);
                    break;
                case TileType::Platform:
                    SDL_SetRenderDrawColor(sdlRenderer, 200, 150, 100, 255);
                    break;
                case TileType::Ladder:
                    SDL_SetRenderDrawColor(sdlRenderer, 100, 200, 100, 255);
                    break;
                default:
                    continue;
            }
            
            SDL_RenderFillRect(sdlRenderer, &tileRect);
        }
    }
}

int Tilemap::getIndex(int x, int y) const {
    return y * width + x;
}

bool Tilemap::isValidPosition(int x, int y) const {
    return x >= 0 && x < width && y >= 0 && y < height;
}

} // namespace PixelWell
