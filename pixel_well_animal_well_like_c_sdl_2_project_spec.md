# Pixel-Well (Animal Well–like) — C++/SDL2 Project Spec

**Status:** v0.1 (draft)  
**Author:** You + ChatGPT  
**Style:** moody pixel-art exploration, puzzle-driven Metroidvania  
**License:** TBD (recommend MIT for code, separate license for assets)

---

## 1) High-level Vision
A tightly scoped, secrets-heavy 2D exploration game with systemic puzzles, minimal combat, and dense environmental interactivity. The game targets a **native 320×180 base resolution (16:9)** with **pixel-perfect integer scaling** to modern displays.

**Primary pillars**
- Discovery > combat; progression through tools and world knowledge.
- Tactile controls, strong feedback, micro-animation and SFX-rich world.
- Dense, looping level layouts with “aha!” shortcuts and meta puzzles.

---

## 2) Target Platforms
- **Windows** (x64), **macOS** (Apple Silicon + Intel), **Linux** (x64), **Steam Deck** (SteamOS 3 / Arch Linux)
- **Render backend:** SDL2 + SDL_Renderer or SDL + OpenGL (switchable via CMake option)
- **Controller:** Xbox/PlayStation/Switch via SDL_GameController API; Steam Input compatible
- **Audio:** SDL_mixer

**Steam Deck notes**
- Preferred: **native Linux build** shipped on Steam; Proton fallback acceptable.
- Ensure **GameMode** (optional) and **fullscreen borderless** supported.
- Provide **glyphs** for Deck controls; default to **A/B/X/Y, L/R, D‑Pad, analog**.

---

## 3) Technical Stack
- **Language:** C++20
- **Frameworks/Libraries:** SDL2, SDL2_image, SDL2_mixer, SDL2_ttf
- **Optional:** fmt, spdlog, nlohmann_json, glm (math), EnTT (ECS), tinyfiledialogs
- **Build:** CMake (>=3.20), Ninja/Make/MSBuild/Xcode generators
- **Assets:** PNG for sprites/tiles, OGG/WAV for audio, TTF for fonts, JSON/TOML for data

---

## 4) Resolution & Rendering
- **Base logical resolution:** **320×180** (16:9). All gameplay uses **logical pixels**.
- **Scaling:** integer scale to nearest fit; letterbox/pillarbox with black bars if needed.
- **Pixel-perfect:** disable linear filtering; use **nearest-neighbor** scaling.
- **Frame rate target:** 60 FPS (uncapped in menus allowed).
- **VSync:** configurable (on by default).

**Camera**
- Screen-space camera with pixel snapping. Smooth pans within integer units.

**Render pipeline** (SDL_Renderer path)
1. Render into an offscreen **320×180** target texture.
2. Scale-blit to window at integer multiple.

---

## 5) Project Structure
```
/game
  /assets
    /audio        # SFX, music
    /fonts
    /shaders      # if using OpenGL path
    /sprites
    /tilesets
  /cmake          # Find modules or helper scripts
  /docs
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
  CMakeLists.txt
  README.md
```

---

## 6) CMake (top-level example)
```cmake
cmake_minimum_required(VERSION 3.20)
project(PixelWell VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(PIXELWELL_USE_OPENGL "Use OpenGL backend" OFF)
option(PIXELWELL_BUILD_TESTS "Build tests" ON)

# Prefer modules if available, else pkg-config/fallback
find_package(SDL2 REQUIRED)
find_package(SDL2_image REQUIRED)
find_package(SDL2_mixer REQUIRED)
find_package(SDL2_ttf REQUIRED)

# Optional deps (use FetchContent or find_package as desired)
# find_package(fmt QUIET)
# find_package(spdlog QUIET)
# find_package(nlohmann_json QUIET)

file(GLOB_RECURSE GAME_SOURCES CONFIGURE_DEPENDS src/*.cpp src/*.c)
add_executable(pixelwell ${GAME_SOURCES})

# Include dirs
target_include_directories(pixelwell PRIVATE src)

# Link
target_link_libraries(pixelwell PRIVATE
    SDL2::SDL2 SDL2::SDL2main
    SDL2::SDL2_image
    SDL2::SDL2_mixer
    SDL2::SDL2_ttf
)

if(PIXELWELL_USE_OPENGL)
  find_package(OpenGL REQUIRED)
  target_link_libraries(pixelwell PRIVATE OpenGL::GL)
  target_compile_definitions(pixelwell PRIVATE PIXELWELL_OPENGL=1)
endif()

# Platform-specific tweaks
if(WIN32)
  target_compile_definitions(pixelwell PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
elseif(APPLE)
  # Create app bundle later; ensure @rpath handling for SDL frameworks if used
  target_compile_options(pixelwell PRIVATE -Wall -Wextra)
else()
  target_compile_options(pixelwell PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Install rules (assets + binary)
install(TARGETS pixelwell RUNTIME DESTINATION bin)
install(DIRECTORY assets/ DESTINATION share/pixelwell/assets)
```

---

## 7) Minimal `main.cpp` skeleton
```cpp
#include <SDL.h>
#include <cstdio>

static const int LOGICAL_W = 320;
static const int LOGICAL_H = 180;

int main(int, char**) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER) != 0) {
        std::fprintf(stderr, "SDL_Init Error: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window* win = SDL_CreateWindow(
        "PixelWell", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        LOGICAL_W * 3, LOGICAL_H * 3, SDL_WINDOW_RESIZABLE);
    if (!win) { std::fprintf(stderr, "Window Error: %s\n", SDL_GetError()); return 1; }

    SDL_Renderer* ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0"); // nearest

    // Render to offscreen texture for pixel-perfect scaling
    SDL_Texture* target = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, LOGICAL_W, LOGICAL_H);

    bool running = true; SDL_Event e; int scale = 3;
    auto computeScale = [&](int w, int h){ return std::max(1, std::min(w/LOGICAL_W, h/LOGICAL_H)); };

    while (running) {
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;
            if (e.type == SDL_WINDOWEVENT && e.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
                int w = e.window.data1, h = e.window.data2; scale = computeScale(w,h);
            }
        }

        SDL_SetRenderTarget(ren, target);
        SDL_SetRenderDrawColor(ren, 12, 12, 16, 255); // clear game buffer
        SDL_RenderClear(ren);

        // TODO: game update & render here (logical 320x180)

        SDL_SetRenderTarget(ren, nullptr);
        int ww, wh; SDL_GetWindowSize(win, &ww, &wh);
        scale = computeScale(ww, wh);
        int dstW = LOGICAL_W*scale, dstH = LOGICAL_H*scale;
        SDL_Rect dst{ (ww-dstW)/2, (wh-dstH)/2, dstW, dstH };

        // letterbox bars are implicit; clear backbuffer first
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
        SDL_RenderClear(ren);
        SDL_RenderCopy(ren, target, nullptr, &dst);
        SDL_RenderPresent(ren);
    }

    SDL_DestroyTexture(target);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
```

---

## 8) Cross‑Platform Build Instructions
**Prereqs**
- **Windows:** MSVC (VS 2022) or clang-cl + vcpkg/SDL developer libs.
- **macOS:** Xcode CLT, Homebrew (`brew install sdl2 sdl2_image sdl2_mixer sdl2_ttf cmake ninja`).
- **Linux / Steam Deck:** `sudo pacman -S sdl2 sdl2_image sdl2_mixer sdl2_ttf cmake ninja` (Arch) or equivalent apt/dnf.

**Configure & build**
```
mkdir -p build && cd build
cmake -G Ninja -DCMAKE_BUILD_TYPE=Release ..
ninja
./pixelwell   # (Linux/macOS) or .\\pixelwell.exe (Windows)
```

**CMake options**
- `-DPIXELWELL_USE_OPENGL=ON` — enable OpenGL renderer path.
- `-DPIXELWELL_BUILD_TESTS=OFF` — skip tests for quicker CI.

---

## 9) Input System
- Use **SDL_GameController** API for unified mappings; read keyboard as fallback.
- Actions: Move (L/R), Jump, Interact, Tool1, Tool2, Pause, Map.
- Bindings defined in JSON (remappable), saved per-device GUID.
- Detect Steam Deck profile; supply default glyphs/prompts.

---

## 10) Audio
- SDL_mixer; 48kHz stereo. Music OGG loop points; SFX WAV/OGG.
- Simple mixer with categories (music, sfx, ui). Per-category volume.

---

## 11) Physics & Collision
- Tile-based world (grid 8×8 or 16×16); AABB collisions.
- Sub-pixel movement stored as fixed-point; visual snaps to integer.
- One-way platforms, ladders, water, moving platforms.

---

## 12) World/Content Pipeline
- **Tilemaps**: JSON (Tiled) with layers: collision, hazards, triggers, decor.
- **Entities**: JSON- or ECS-driven prefabs (id, sprite, behavior params).
- **Scripting**: lightweight event system (signals: onEnterTile, onUse, onSolved).
- **Localization**: string table JSON per locale.

---

## 13) Save/Config
- Config file (JSON): video (vsync, fullscreen, scale), audio volumes, bindings.
- Save slots: compact JSON or binary blob; checksum + version.
- Cross‑platform save locations (~/.local/share/PixelWell, %APPDATA%, ~/Library/Application Support/).

---

## 14) UI / UX
- Minimal HUD; pause menu with settings.
- Accessibility: remapping, toggles for flashes/camera shake, colorblind-friendly palettes.

---

## 15) Tooling & CI
- **CI:** GitHub Actions building Win/macOS/Linux with CMake + cache.
- **Static analysis:** clang-tidy, cppcheck; warning-as-error in CI.
- **Packaging:** CPack or custom scripts to bundle SDL deps & assets.

---

## 16) Test Plan
- Headless logic tests (where possible).
- Frame pacing and input latency checks (manual + automated capture where feasible).
- Steam Deck profile smoke test: battery, thermals, input glyphs, suspend/resume.

---

## 17) Milestones (suggested)
**M0 – Boot & Box (1–2 wks)**
- CMake + SDL bring‑up, window, render-to-texture, integer scaling, input.

**M1 – Player Loop (2–3 wks)**
- Movement, collisions, camera, one tileset, one enemy, checkpoint save.

**M2 – Tools & Puzzles (3–4 wks)**
- First tool, triggers, doors, simple scripting/events, basic UI.

**M3 – Vertical Slice (4–6 wks)**
- 2–3 biomes, audio pass, polish baseline, Steam Deck test, packaging.

---

## 18) Risks & Mitigations
- **Frame pacing / input latency:** use VSYNC, avoid blocking I/O on main thread.
- **Steam Deck perf:** cap draw calls, batch sprites, avoid heavy shaders.
- **Content creep:** lock vertical slice scope; use checklists per milestone.

---

## 19) Next Inputs From You
- Art constraints (tile size, palette, animation budget)
- Specific mechanics/tools and progression map
- Save/permadeath rules; hint system
- Desired optional tech (ECS vs simple scene graph, OpenGL path)

> Add details and we’ll update this spec + generate code scaffolding and per‑OS build scripts.

