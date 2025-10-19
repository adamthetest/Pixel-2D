#pragma once

#include <SDL.h>
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <string>
#include <vector>

// Forward declarations
namespace PixelWell {
    enum class ToolType;
    class ToolSystem;
    class Camera;
    class InputManager;
}

namespace PixelWell {

// UI Element types
enum class UIElementType {
    Panel,
    Button,
    Label,
    InventorySlot
};

// UI Element component
struct UIElement {
    UIElementType type = UIElementType::Panel;
    glm::vec2 position;
    glm::vec2 size;
    bool visible = true;
    bool active = true;
    std::string text;
    int layer = 0; // Higher layer = drawn on top
};

// UI Panel component for grouping elements
struct UIPanel {
    glm::vec2 position;
    glm::vec2 size;
    bool visible = true;
    int layer = 0;
};

// Inventory UI component
struct InventoryUI {
    bool visible = true;
    glm::vec2 position;
    glm::vec2 slotSize;
    int maxSlots = 4;
    int selectedSlot = 0;
};

class UISystem {
public:
    UISystem(entt::registry& registry);
    
    // UI Management
    entt::entity createPanel(glm::vec2 position, glm::vec2 size, int layer = 0);
    entt::entity createLabel(glm::vec2 position, const std::string& text, int layer = 1);
    entt::entity createInventorySlot(glm::vec2 position, glm::vec2 size, int slotIndex, int layer = 1);
    
    // Inventory UI
    entt::entity createInventoryUI(glm::vec2 position);
    void updateInventoryUI(entt::entity inventoryEntity, entt::entity playerEntity, const class ToolSystem& toolSystem);
    
    // Rendering
    void render(SDL_Renderer* renderer, const class Camera& camera);
    
    // Input handling
    bool handleInput(const class InputManager& input);
    
    // Utility
    void setElementVisible(entt::entity element, bool visible);
    void setPanelVisible(entt::entity panel, bool visible);

private:
    entt::registry& registry;
    
    // UI constants
    static constexpr int UI_LAYER_BACKGROUND = 0;
    static constexpr int UI_LAYER_CONTENT = 1;
    static constexpr int UI_LAYER_OVERLAY = 2;
    
    // Colors
    static constexpr SDL_Color COLOR_BACKGROUND = {20, 20, 25, 200};
    static constexpr SDL_Color COLOR_BORDER = {100, 100, 120, 255};
    static constexpr SDL_Color COLOR_SELECTED = {255, 200, 100, 255};
    static constexpr SDL_Color COLOR_TEXT = {255, 255, 255, 255};
    static constexpr SDL_Color COLOR_TOOL_WAND = {100, 255, 100, 255};
    static constexpr SDL_Color COLOR_TOOL_BOMB = {255, 100, 100, 255};
    static constexpr SDL_Color COLOR_TOOL_DISC = {100, 100, 255, 255};
    static constexpr SDL_Color COLOR_TOOL_FLUTE = {255, 255, 100, 255};
    
    // Helper methods
    void renderPanel(SDL_Renderer* renderer, entt::entity entity);
    void renderLabel(SDL_Renderer* renderer, entt::entity entity);
    void renderInventorySlot(SDL_Renderer* renderer, entt::entity entity, ToolType toolType, bool selected);
    void renderInventoryUI(SDL_Renderer* renderer, entt::entity inventoryEntity);
    SDL_Color getToolColor(ToolType toolType) const;
    std::string getToolName(ToolType toolType) const;
};

} // namespace PixelWell
