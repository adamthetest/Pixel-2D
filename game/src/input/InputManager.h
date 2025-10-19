#pragma once

#include <SDL.h>
#include <unordered_map>
#include <string>

namespace PixelWell {

enum class Action {
    MoveLeft,
    MoveRight,
    Jump,
    Interact,
    Tool1,
    Tool2,
    Pause,
    Map
};

class InputManager {
public:
    InputManager();
    ~InputManager();

    void update();
    bool isActionPressed(Action action) const;
    bool isActionJustPressed(Action action) const;
    bool isActionJustReleased(Action action) const;
    
    // Gamepad support
    void addGamepad(int deviceIndex);
    void removeGamepad(int deviceIndex);
    bool hasGamepad() const { return gamepad != nullptr; }
    
    // Tool actions
    bool isToolUsePressed() const;
    bool isToolNextPressed() const;
    bool isToolPrevPressed() const;
    
    // Configuration
    void loadBindings();
    void saveBindings();
    void setBinding(Action action, SDL_Scancode key);

private:
    std::unordered_map<Action, SDL_Scancode> keyBindings;
    std::unordered_map<Action, bool> actionStates;
    std::unordered_map<Action, bool> previousActionStates;
    
    SDL_GameController* gamepad = nullptr;
    int gamepadIndex = -1;
    
    void initializeDefaultBindings();
    bool isKeyPressed(SDL_Scancode key) const;
    bool isGamepadButtonPressed(int button) const;
};

} // namespace PixelWell
