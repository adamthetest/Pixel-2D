#include <SDL.h>
#include <cstdio>
#include <algorithm>
#include <spdlog/spdlog.h>
#include <nlohmann/json.hpp>
#include <glm/glm.hpp>
#include <entt/entt.hpp>
#include <tinyfiledialogs.h>

#include "core/Constants.h"
#include "input/InputManager.h"
#include "world/PlayerSystem.h"
#include "world/ToolSystem.h"
#include "world/InteractiveSystem.h"
#include "world/Tilemap.h"
#include "gfx/Camera.h"
#include "ui/UISystem.h"

using namespace PixelWell;

int main(int, char**) {
    // Initialize logging
    spdlog::set_level(spdlog::level::info);
    spdlog::info("Starting Pixel-Well - M1 Player Loop Demo!");

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER) != 0) {
        spdlog::error("SDL_Init Error: {}", SDL_GetError());
        return 1;
    }

    SDL_Window* win = SDL_CreateWindow(
        "PixelWell - Player Loop Demo", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        LOGICAL_W * 3, LOGICAL_H * 3, SDL_WINDOW_RESIZABLE);
    if (!win) { 
        spdlog::error("Window Error: {}", SDL_GetError()); 
        return 1; 
    }

    SDL_Renderer* ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0"); // nearest

    // Render to offscreen texture for pixel-perfect scaling
    SDL_Texture* target = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, LOGICAL_W, LOGICAL_H);

    // Initialize game systems
    entt::registry registry;
    InputManager inputManager;
    PlayerSystem playerSystem(registry);
    ToolSystem toolSystem(registry);
    InteractiveSystem interactiveSystem(registry);
    Camera camera;
    Tilemap tilemap(50, 12, 16); // 50x12 tiles, 16px each (12 tiles = 192px height, fits in 180px screen)
    UISystem uiSystem(registry);
    
    // Create player
    playerSystem.createPlayer(glm::vec2(80.0f, 120.0f)); // Start above ground, visible on screen
    playerSystem.setTilemap(&tilemap);
    
    // Give player some tools to start with
    auto playerEntity = registry.view<Position>().begin()[0];
    toolSystem.giveTool(playerEntity, ToolType::Wand);
    toolSystem.giveTool(playerEntity, ToolType::Bomb);
    
    // Create inventory UI
    glm::vec2 inventoryPos = glm::vec2(10, 10); // Top-left corner
    auto inventoryUI = uiSystem.createInventoryUI(inventoryPos);
    
    // Create some interactive objects for testing
    auto door1 = interactiveSystem.createDoor(glm::vec2(200, 160), glm::vec2(16, 32), DoorType::Sliding);
    interactiveSystem.setRequiredTool(door1, ToolType::Wand);
    
    auto door2 = interactiveSystem.createDoor(glm::vec2(300, 160), glm::vec2(16, 32), DoorType::Rising);
    interactiveSystem.setRequiredTool(door2, ToolType::Bomb);
    
    auto trigger1 = interactiveSystem.createTrigger(glm::vec2(150, 160), glm::vec2(16, 8), TriggerType::PressurePlate);
    interactiveSystem.connectTriggerToObject(trigger1, door1);
    
    bool running = true; 
    SDL_Event e; 
    int scale = 3;
    auto computeScale = [&](int w, int h){ return std::max(1, std::min(w/LOGICAL_W, h/LOGICAL_H)); };

    // Game loop timing
    Uint64 lastTime = SDL_GetPerformanceCounter();
    Uint64 frequency = SDL_GetPerformanceFrequency();

    spdlog::info("Game loop started. Use WASD to move, SPACE to jump, ESC to exit.");

    while (running) {
        // Calculate delta time
        Uint64 currentTime = SDL_GetPerformanceCounter();
        float deltaTime = static_cast<float>(currentTime - lastTime) / frequency;
        lastTime = currentTime;
        
        // Cap delta time to prevent large jumps
        deltaTime = std::min(deltaTime, 1.0f / 30.0f); // Cap at 30 FPS minimum

        // Handle events
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;
            if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE) running = false;
            if (e.type == SDL_WINDOWEVENT && e.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
                int w = e.window.data1, h = e.window.data2; scale = computeScale(w,h);
            }
            
            // Handle gamepad events
            if (e.type == SDL_CONTROLLERDEVICEADDED) {
                inputManager.addGamepad(e.cdevice.which);
            }
            if (e.type == SDL_CONTROLLERDEVICEREMOVED) {
                inputManager.removeGamepad(e.cdevice.which);
            }
        }

        // Update game systems
        inputManager.update();
        playerSystem.handleInput(inputManager);
        playerSystem.handleToolInput(inputManager, toolSystem);
        playerSystem.update(deltaTime);
        toolSystem.update(deltaTime);
        interactiveSystem.update(deltaTime);
        
        // Update UI
        uiSystem.updateInventoryUI(inventoryUI, playerEntity, toolSystem);
        
        // Update camera to follow player
        auto view = registry.view<Position>();
        for (auto entity : view) {
            auto& pos = view.get<Position>(entity);
            camera.followTarget(pos.pos);
            break; // Only follow first entity (player)
        }
        camera.update(deltaTime);

        // Render
        SDL_SetRenderTarget(ren, target);
        SDL_SetRenderDrawColor(ren, 12, 12, 16, 255); // clear game buffer
        SDL_RenderClear(ren);

        // Draw tilemap
        tilemap.render(ren, camera);

        // Draw player
        auto playerView = registry.view<Position, Collider>();
        for (auto entity : playerView) {
            auto& pos = playerView.get<Position>(entity);
            auto& collider = playerView.get<Collider>(entity);
            
            // Convert world position to screen position
            glm::vec2 screenPos = camera.worldToScreen(pos.pos);
            
            SDL_Rect playerRect = {
                static_cast<int>(screenPos.x), 
                static_cast<int>(screenPos.y),
                static_cast<int>(collider.size.x), 
                static_cast<int>(collider.size.y)
            };
            SDL_SetRenderDrawColor(ren, 255, 100, 100, 255);
            SDL_RenderFillRect(ren, &playerRect);
        }
        
        // Draw tool effects
        auto toolEffectView = registry.view<Position, Collider, ToolEffect>();
        for (auto entity : toolEffectView) {
            auto& pos = toolEffectView.get<Position>(entity);
            auto& collider = toolEffectView.get<Collider>(entity);
            auto& effect = toolEffectView.get<ToolEffect>(entity);
            
            // Convert world position to screen position
            glm::vec2 screenPos = camera.worldToScreen(pos.pos);
            
            SDL_Rect effectRect = {
                static_cast<int>(screenPos.x), 
                static_cast<int>(screenPos.y),
                static_cast<int>(collider.size.x), 
                static_cast<int>(collider.size.y)
            };
            
            // Color based on tool type
            switch (effect.requiredTool) {
                case ToolType::Wand:
                    SDL_SetRenderDrawColor(ren, 100, 255, 100, 255); // Green
                    break;
                case ToolType::Bomb:
                    SDL_SetRenderDrawColor(ren, 255, 100, 100, 255); // Red
                    break;
                case ToolType::Disc:
                    SDL_SetRenderDrawColor(ren, 100, 100, 255, 255); // Blue
                    break;
                case ToolType::Flute:
                    SDL_SetRenderDrawColor(ren, 255, 255, 100, 255); // Yellow
                    break;
                default:
                    SDL_SetRenderDrawColor(ren, 200, 200, 200, 255); // Gray
                    break;
            }
            SDL_RenderFillRect(ren, &effectRect);
        }
        
        // Draw doors
        auto doorView = registry.view<Position, Collider, Door>();
        for (auto entity : doorView) {
            auto& pos = doorView.get<Position>(entity);
            auto& collider = doorView.get<Collider>(entity);
            auto& door = doorView.get<Door>(entity);
            
            // Convert world position to screen position
            glm::vec2 screenPos = camera.worldToScreen(pos.pos);
            
            SDL_Rect doorRect = {
                static_cast<int>(screenPos.x), 
                static_cast<int>(screenPos.y),
                static_cast<int>(collider.size.x), 
                static_cast<int>(collider.size.y)
            };
            
            // Color based on door state
            if (door.isOpen) {
                SDL_SetRenderDrawColor(ren, 100, 200, 100, 255); // Green when open
            } else {
                SDL_SetRenderDrawColor(ren, 150, 100, 50, 255); // Brown when closed
            }
            SDL_RenderFillRect(ren, &doorRect);
            
            // Draw border
            SDL_SetRenderDrawColor(ren, 200, 200, 200, 255);
            SDL_RenderDrawRect(ren, &doorRect);
        }
        
        // Draw triggers
        auto triggerView = registry.view<Position, Collider, Trigger>();
        for (auto entity : triggerView) {
            auto& pos = triggerView.get<Position>(entity);
            auto& collider = triggerView.get<Collider>(entity);
            auto& trigger = triggerView.get<Trigger>(entity);
            
            // Convert world position to screen position
            glm::vec2 screenPos = camera.worldToScreen(pos.pos);
            
            SDL_Rect triggerRect = {
                static_cast<int>(screenPos.x), 
                static_cast<int>(screenPos.y),
                static_cast<int>(collider.size.x), 
                static_cast<int>(collider.size.y)
            };
            
            // Color based on trigger state
            if (trigger.isActive) {
                SDL_SetRenderDrawColor(ren, 255, 200, 100, 255); // Orange when active
            } else {
                SDL_SetRenderDrawColor(ren, 100, 100, 200, 255); // Blue when inactive
            }
            SDL_RenderFillRect(ren, &triggerRect);
            
            // Draw border
            SDL_SetRenderDrawColor(ren, 255, 255, 255, 255);
            SDL_RenderDrawRect(ren, &triggerRect);
        }
        
        // Render UI (on top of everything)
        uiSystem.render(ren, camera);

        // Present to screen
        SDL_SetRenderTarget(ren, nullptr);
        int ww, wh; SDL_GetWindowSize(win, &ww, &wh);
        scale = computeScale(ww, wh);
        int dstW = LOGICAL_W*scale, dstH = LOGICAL_H*scale;
        SDL_Rect dst{ (ww-dstW)/2, (wh-dstH)/2, dstW, dstH };

        SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
        SDL_RenderClear(ren);
        SDL_RenderCopy(ren, target, nullptr, &dst);
        SDL_RenderPresent(ren);
    }

    spdlog::info("Shutting down...");
    SDL_DestroyTexture(target);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}