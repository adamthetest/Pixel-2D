#include "InputManager.h"
#include <spdlog/spdlog.h>
#include <nlohmann/json.hpp>

namespace PixelWell {

InputManager::InputManager() {
    initializeDefaultBindings();
    loadBindings();
}

InputManager::~InputManager() {
    if (gamepad) {
        SDL_GameControllerClose(gamepad);
    }
}

void InputManager::initializeDefaultBindings() {
    keyBindings[Action::MoveLeft] = SDL_SCANCODE_A;
    keyBindings[Action::MoveRight] = SDL_SCANCODE_D;
    keyBindings[Action::Jump] = SDL_SCANCODE_SPACE;
    keyBindings[Action::Interact] = SDL_SCANCODE_E;
    keyBindings[Action::Tool1] = SDL_SCANCODE_Q;
    keyBindings[Action::Tool2] = SDL_SCANCODE_W;
    keyBindings[Action::Pause] = SDL_SCANCODE_ESCAPE;
    keyBindings[Action::Map] = SDL_SCANCODE_M;
}

void InputManager::update() {
    // Store previous states
    previousActionStates = actionStates;
    
    // Update keyboard states
    for (auto& [action, scancode] : keyBindings) {
        actionStates[action] = isKeyPressed(scancode);
    }
    
    // Update gamepad states if available
    if (gamepad && SDL_GameControllerGetAttached(gamepad)) {
        // Map gamepad buttons to actions
        actionStates[Action::MoveLeft] |= SDL_GameControllerGetButton(gamepad, SDL_CONTROLLER_BUTTON_DPAD_LEFT) ||
                                         (SDL_GameControllerGetAxis(gamepad, SDL_CONTROLLER_AXIS_LEFTX) < -16384);
        actionStates[Action::MoveRight] |= SDL_GameControllerGetButton(gamepad, SDL_CONTROLLER_BUTTON_DPAD_RIGHT) ||
                                          (SDL_GameControllerGetAxis(gamepad, SDL_CONTROLLER_AXIS_LEFTX) > 16384);
        actionStates[Action::Jump] |= SDL_GameControllerGetButton(gamepad, SDL_CONTROLLER_BUTTON_A);
        actionStates[Action::Interact] |= SDL_GameControllerGetButton(gamepad, SDL_CONTROLLER_BUTTON_B);
        actionStates[Action::Tool1] |= SDL_GameControllerGetButton(gamepad, SDL_CONTROLLER_BUTTON_X);
        actionStates[Action::Tool2] |= SDL_GameControllerGetButton(gamepad, SDL_CONTROLLER_BUTTON_Y);
        actionStates[Action::Pause] |= SDL_GameControllerGetButton(gamepad, SDL_CONTROLLER_BUTTON_START);
    }
}

bool InputManager::isActionPressed(Action action) const {
    auto it = actionStates.find(action);
    return it != actionStates.end() && it->second;
}

bool InputManager::isActionJustPressed(Action action) const {
    auto current = actionStates.find(action);
    auto previous = previousActionStates.find(action);
    
    bool currentPressed = current != actionStates.end() && current->second;
    bool previousPressed = previous != previousActionStates.end() && previous->second;
    
    return currentPressed && !previousPressed;
}

bool InputManager::isActionJustReleased(Action action) const {
    auto current = actionStates.find(action);
    auto previous = previousActionStates.find(action);
    
    bool currentPressed = current != actionStates.end() && current->second;
    bool previousPressed = previous != previousActionStates.end() && previous->second;
    
    return !currentPressed && previousPressed;
}

void InputManager::addGamepad(int deviceIndex) {
    if (SDL_IsGameController(deviceIndex)) {
        gamepad = SDL_GameControllerOpen(deviceIndex);
        if (gamepad) {
            gamepadIndex = deviceIndex;
            spdlog::info("Gamepad connected: {}", SDL_GameControllerName(gamepad));
        }
    }
}

void InputManager::removeGamepad(int deviceIndex) {
    if (gamepadIndex == deviceIndex) {
        spdlog::info("Gamepad disconnected");
        SDL_GameControllerClose(gamepad);
        gamepad = nullptr;
        gamepadIndex = -1;
    }
}

void InputManager::loadBindings() {
    // TODO: Load from JSON config file
    spdlog::debug("Loading input bindings from config");
}

void InputManager::saveBindings() {
    // TODO: Save to JSON config file
    spdlog::debug("Saving input bindings to config");
}

void InputManager::setBinding(Action action, SDL_Scancode key) {
    keyBindings[action] = key;
    spdlog::info("Set binding for action {} to key {}", static_cast<int>(action), SDL_GetScancodeName(key));
}

bool InputManager::isKeyPressed(SDL_Scancode key) const {
    const Uint8* state = SDL_GetKeyboardState(nullptr);
    return state[key];
}

bool InputManager::isGamepadButtonPressed(int button) const {
    if (!gamepad) return false;
    return SDL_GameControllerGetButton(gamepad, static_cast<SDL_GameControllerButton>(button));
}

bool InputManager::isToolUsePressed() const {
    return isActionPressed(Action::Tool1);
}

bool InputManager::isToolNextPressed() const {
    return isActionJustPressed(Action::Tool2);
}

bool InputManager::isToolPrevPressed() const {
    // Use interact key for tool previous for now
    return isActionJustPressed(Action::Interact);
}

} // namespace PixelWell
