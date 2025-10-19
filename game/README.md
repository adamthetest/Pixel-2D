# Pixel-Well

A tightly scoped, secrets-heavy 2D exploration game with systemic puzzles, minimal combat, and dense environmental interactivity. Built with C++ and SDL2.

## Features

- **Native 320×180 base resolution** with pixel-perfect integer scaling
- **Cross-platform support**: Windows, macOS, Linux, Steam Deck
- **Controller support**: Xbox/PlayStation/Switch via SDL_GameController API
- **Pixel-perfect rendering** with nearest-neighbor scaling
- **60 FPS target** with VSync support
- **ECS architecture** with EnTT for efficient entity management
- **Modern C++20** with fmt for formatting and spdlog for logging
- **JSON data loading** with nlohmann_json
- **Mathematical utilities** with GLM
- **File dialogs** with tinyfiledialogs

## Technical Stack

- **Language:** C++20
- **Frameworks/Libraries:** SDL2, SDL2_image, SDL2_mixer, SDL2_ttf
- **Additional Libraries:** fmt, spdlog, nlohmann_json, glm (math), EnTT (ECS), tinyfiledialogs
- **Build:** CMake (>=3.20), Ninja/Make/MSBuild/Xcode generators
- **Assets:** PNG for sprites/tiles, OGG/WAV for audio, TTF for fonts, JSON/TOML for data

## Prerequisites

### macOS
```bash
brew install sdl2 sdl2_image sdl2_mixer sdl2_ttf cmake ninja
```

### Linux / Steam Deck
```bash
sudo pacman -S sdl2 sdl2_image sdl2_mixer sdl2_ttf cmake ninja
```

### Windows
- MSVC (VS 2022) or clang-cl
- vcpkg or SDL developer libraries

## Building

```bash
cd game
mkdir -p build && cd build
cmake -G Ninja -DCMAKE_BUILD_TYPE=Release ..
ninja
./pixelwell   # (Linux/macOS) or .\\pixelwell.exe (Windows)
```

## CMake Options

- `-DPIXELWELL_USE_OPENGL=ON` — enable OpenGL renderer path
- `-DPIXELWELL_BUILD_TESTS=OFF` — skip tests for quicker CI

## Project Structure

```
/game
  /assets
    /audio        # SFX, music
    /fonts
    /shaders      # if using OpenGL path
    /sprites
    /tilesets
  /src
    /core         # app, platform, time, logging
    /gfx          # renderer, camera, texture manager
    /input        # input mapping (keyboard/gamepad)
    /audio        # audio engine wrappers
    /ecs          # (optional) ECS systems & components
    /world        # tilemap, collisions, entities, scripting hooks
    /ui           # pause menu, HUD, prompts
    /data         # loaders for JSON/TOML
    main.cpp
  /tests          # unit/functional tests
```

## Development Status

**Current Milestone: M1 – Player Loop** ✅ COMPLETED
- ✅ Input system with keyboard and gamepad support
- ✅ Player character with physics-based movement
- ✅ Camera system with smooth following
- ✅ Tilemap system with collision detection
- ✅ ECS architecture with EnTT
- ✅ Delta time-based game loop
- ✅ Basic level with platforms

**Next Milestone: M2 – Tools & Puzzles**
- 🔄 First tool implementation
- 🔄 Triggers and doors
- 🔄 Simple scripting/events system
- 🔄 Basic UI and pause menu
- 🔄 Checkpoint save system

## License

TBD (recommend MIT for code, separate license for assets)
