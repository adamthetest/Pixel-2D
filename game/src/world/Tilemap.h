#pragma once

#include <glm/glm.hpp>
#include <entt/entt.hpp>
#include <vector>

namespace PixelWell {

enum class TileType {
    Empty = 0,
    Solid = 1,
    Platform = 2,
    Ladder = 3
};

struct Tile {
    TileType type = TileType::Empty;
    glm::vec2 position;
    bool isCollidable = false;
};

// Forward declarations
class Camera;

class Tilemap {
public:
    Tilemap(int width, int height, int tileSize = 16);
    
    void setTile(int x, int y, TileType type);
    TileType getTile(int x, int y) const;
    
    bool isCollidable(int x, int y) const;
    bool checkCollision(const glm::vec2& position, const glm::vec2& size) const;
    
    void render(void* renderer, const Camera& camera) const;
    
    int getWidth() const { return width; }
    int getHeight() const { return height; }
    int getTileSize() const { return tileSize; }

private:
    int width, height, tileSize;
    std::vector<TileType> tiles;
    
    int getIndex(int x, int y) const;
    bool isValidPosition(int x, int y) const;
};

} // namespace PixelWell
