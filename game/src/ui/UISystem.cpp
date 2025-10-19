#include "UISystem.h"
#include "../world/ToolSystem.h"
#include "../world/PlayerSystem.h"
#include "../gfx/Camera.h"
#include "../input/InputManager.h"
#include "../core/Constants.h"
#include <spdlog/spdlog.h>
#include <algorithm>

namespace PixelWell {

UISystem::UISystem(entt::registry& registry) : registry(registry) {
}

entt::entity UISystem::createPanel(glm::vec2 position, glm::vec2 size, int layer) {
    auto entity = registry.create();
    
    UIElement element;
    element.type = UIElementType::Panel;
    element.position = position;
    element.size = size;
    element.layer = layer;
    registry.emplace<UIElement>(entity, element);
    
    UIPanel panel;
    panel.position = position;
    panel.size = size;
    panel.layer = layer;
    registry.emplace<UIPanel>(entity, panel);
    
    return entity;
}

entt::entity UISystem::createLabel(glm::vec2 position, const std::string& text, int layer) {
    auto entity = registry.create();
    
    UIElement element;
    element.type = UIElementType::Label;
    element.position = position;
    element.size = glm::vec2(text.length() * 8, 16); // Rough text size
    element.text = text;
    element.layer = layer;
    registry.emplace<UIElement>(entity, element);
    
    return entity;
}

entt::entity UISystem::createInventorySlot(glm::vec2 position, glm::vec2 size, int slotIndex, int layer) {
    auto entity = registry.create();
    
    UIElement element;
    element.type = UIElementType::InventorySlot;
    element.position = position;
    element.size = size;
    element.layer = layer;
    element.text = std::to_string(slotIndex);
    registry.emplace<UIElement>(entity, element);
    
    return entity;
}

entt::entity UISystem::createInventoryUI(glm::vec2 position) {
    auto inventoryEntity = registry.create();
    
    InventoryUI inventory;
    inventory.position = position;
    inventory.slotSize = glm::vec2(32, 32);
    registry.emplace<InventoryUI>(inventoryEntity, inventory);
    
    // Create background panel
    glm::vec2 panelSize = glm::vec2(inventory.maxSlots * inventory.slotSize.x + 8, inventory.slotSize.y + 8);
    auto panelEntity = createPanel(position, panelSize, UI_LAYER_BACKGROUND);
    
    // Create inventory slots
    for (int i = 0; i < inventory.maxSlots; i++) {
        glm::vec2 slotPos = position + glm::vec2(4 + i * inventory.slotSize.x, 4);
        createInventorySlot(slotPos, inventory.slotSize, i, UI_LAYER_CONTENT);
    }
    
    spdlog::info("Created inventory UI with {} slots", inventory.maxSlots);
    return inventoryEntity;
}

void UISystem::updateInventoryUI(entt::entity inventoryEntity, entt::entity playerEntity, const ToolSystem& toolSystem) {
    if (!registry.all_of<InventoryUI>(inventoryEntity)) return;
    if (!registry.all_of<ToolInventory>(playerEntity)) return;
    
    auto& inventory = registry.get<InventoryUI>(inventoryEntity);
    const auto& playerInventory = registry.get<ToolInventory>(playerEntity);
    
    inventory.selectedSlot = playerInventory.selectedTool;
}

void UISystem::render(SDL_Renderer* renderer, const Camera& camera) {
    // Render UI elements by layer (background first, overlay last)
    for (int layer = UI_LAYER_BACKGROUND; layer <= UI_LAYER_OVERLAY; layer++) {
        auto view = registry.view<UIElement>();
        for (auto entity : view) {
            auto& element = view.get<UIElement>(entity);
            if (!element.visible || element.layer != layer) continue;
            
            switch (element.type) {
                case UIElementType::Panel:
                    renderPanel(renderer, entity);
                    break;
                case UIElementType::Label:
                    renderLabel(renderer, entity);
                    break;
                case UIElementType::InventorySlot:
                    // Inventory slots are rendered as part of inventory UI
                    break;
            }
        }
        
        // Render inventory UI separately
        auto inventoryView = registry.view<InventoryUI>();
        for (auto inventoryEntity : inventoryView) {
            auto& inventory = inventoryView.get<InventoryUI>(inventoryEntity);
            if (!inventory.visible) continue;
            
            renderInventoryUI(renderer, inventoryEntity);
        }
    }
}

bool UISystem::handleInput(const InputManager& input) {
    // UI input handling (for future use)
    return false;
}

void UISystem::setElementVisible(entt::entity element, bool visible) {
    if (registry.all_of<UIElement>(element)) {
        auto& uiElement = registry.get<UIElement>(element);
        uiElement.visible = visible;
    }
}

void UISystem::setPanelVisible(entt::entity panel, bool visible) {
    if (registry.all_of<UIPanel>(panel)) {
        auto& panelComp = registry.get<UIPanel>(panel);
        panelComp.visible = visible;
    }
}

void UISystem::renderPanel(SDL_Renderer* renderer, entt::entity entity) {
    auto& element = registry.get<UIElement>(entity);
    auto& panel = registry.get<UIPanel>(entity);
    
    if (!panel.visible) return;
    
    SDL_Rect rect = {
        static_cast<int>(element.position.x),
        static_cast<int>(element.position.y),
        static_cast<int>(element.size.x),
        static_cast<int>(element.size.y)
    };
    
    // Draw background
    SDL_SetRenderDrawColor(renderer, COLOR_BACKGROUND.r, COLOR_BACKGROUND.g, COLOR_BACKGROUND.b, COLOR_BACKGROUND.a);
    SDL_RenderFillRect(renderer, &rect);
    
    // Draw border
    SDL_SetRenderDrawColor(renderer, COLOR_BORDER.r, COLOR_BORDER.g, COLOR_BORDER.b, COLOR_BORDER.a);
    SDL_RenderDrawRect(renderer, &rect);
}

void UISystem::renderLabel(SDL_Renderer* renderer, entt::entity entity) {
    auto& element = registry.get<UIElement>(entity);
    
    if (!element.visible) return;
    
    // Simple text rendering using rectangles (placeholder)
    SDL_Rect rect = {
        static_cast<int>(element.position.x),
        static_cast<int>(element.position.y),
        static_cast<int>(element.size.x),
        static_cast<int>(element.size.y)
    };
    
    SDL_SetRenderDrawColor(renderer, COLOR_TEXT.r, COLOR_TEXT.g, COLOR_TEXT.b, COLOR_TEXT.a);
    SDL_RenderDrawRect(renderer, &rect);
}

void UISystem::renderInventorySlot(SDL_Renderer* renderer, entt::entity entity, ToolType toolType, bool selected) {
    auto& element = registry.get<UIElement>(entity);
    
    if (!element.visible) return;
    
    SDL_Rect rect = {
        static_cast<int>(element.position.x),
        static_cast<int>(element.position.y),
        static_cast<int>(element.size.x),
        static_cast<int>(element.size.y)
    };
    
    // Draw slot background
    SDL_Color bgColor = selected ? COLOR_SELECTED : COLOR_BACKGROUND;
    SDL_SetRenderDrawColor(renderer, bgColor.r, bgColor.g, bgColor.b, bgColor.a);
    SDL_RenderFillRect(renderer, &rect);
    
    // Draw tool icon (colored rectangle)
    if (toolType != ToolType::None) {
        SDL_Color toolColor = getToolColor(toolType);
        SDL_Rect iconRect = {
            rect.x + 2, rect.y + 2,
            rect.w - 4, rect.h - 4
        };
        SDL_SetRenderDrawColor(renderer, toolColor.r, toolColor.g, toolColor.b, toolColor.a);
        SDL_RenderFillRect(renderer, &iconRect);
    }
    
    // Draw border
    SDL_SetRenderDrawColor(renderer, COLOR_BORDER.r, COLOR_BORDER.g, COLOR_BORDER.b, COLOR_BORDER.a);
    SDL_RenderDrawRect(renderer, &rect);
}

SDL_Color UISystem::getToolColor(ToolType toolType) const {
    switch (toolType) {
        case ToolType::Wand: return COLOR_TOOL_WAND;
        case ToolType::Bomb: return COLOR_TOOL_BOMB;
        case ToolType::Disc: return COLOR_TOOL_DISC;
        case ToolType::Flute: return COLOR_TOOL_FLUTE;
        default: return COLOR_BORDER;
    }
}

std::string UISystem::getToolName(ToolType toolType) const {
    switch (toolType) {
        case ToolType::Wand: return "Wand";
        case ToolType::Bomb: return "Bomb";
        case ToolType::Disc: return "Disc";
        case ToolType::Flute: return "Flute";
        default: return "None";
    }
}

void UISystem::renderInventoryUI(SDL_Renderer* renderer, entt::entity inventoryEntity) {
    auto& inventory = registry.get<InventoryUI>(inventoryEntity);
    
    // Find the player entity to get their tool inventory
    auto playerView = registry.view<ToolInventory>();
    if (playerView.empty()) return;
    
    auto playerEntity = playerView.begin()[0];
    const auto& playerInventory = registry.get<ToolInventory>(playerEntity);
    
    // Render each slot
    for (int i = 0; i < inventory.maxSlots; i++) {
        glm::vec2 slotPos = inventory.position + glm::vec2(4 + i * inventory.slotSize.x, 4);
        
        ToolType toolType = ToolType::None;
        if (i < playerInventory.tools.size()) {
            toolType = playerInventory.tools[i];
        }
        
        bool selected = (i == inventory.selectedSlot);
        
        // Create a temporary entity for rendering
        auto tempEntity = registry.create();
        UIElement element;
        element.type = UIElementType::InventorySlot;
        element.position = slotPos;
        element.size = inventory.slotSize;
        element.visible = true;
        registry.emplace<UIElement>(tempEntity, element);
        
        renderInventorySlot(renderer, tempEntity, toolType, selected);
        
        registry.destroy(tempEntity);
    }
}

} // namespace PixelWell
