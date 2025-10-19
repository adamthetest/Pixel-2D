cmake_minimum_required(VERSION 3.20)
project(PixelWell VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Include FetchContent for optional dependencies
include(FetchContent)

option(PIXELWELL_USE_OPENGL "Use OpenGL backend" OFF)
option(PIXELWELL_BUILD_TESTS "Build tests" ON)

# Prefer modules if available, else pkg-config/fallback
find_package(SDL2 REQUIRED)
find_package(SDL2_image REQUIRED)
find_package(SDL2_mixer REQUIRED)
find_package(SDL2_ttf REQUIRED)

# Optional dependencies using FetchContent
FetchContent_Declare(
    spdlog
    GIT_REPOSITORY https://github.com/gabime/spdlog.git
    GIT_TAG v1.12.0
    CMAKE_ARGS -DSPDLOG_FMT_EXTERNAL=OFF
)

FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
)

FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.1
)

FetchContent_Declare(
    entt
    GIT_REPOSITORY https://github.com/skypjack/entt.git
    GIT_TAG v3.13.1
)

FetchContent_Declare(
    tinyfiledialogs
    GIT_REPOSITORY https://github.com/native-toolkit/tinyfiledialogs.git
    GIT_TAG master
)

# Make dependencies available
FetchContent_MakeAvailable(spdlog nlohmann_json glm entt tinyfiledialogs)

file(GLOB_RECURSE GAME_SOURCES CONFIGURE_DEPENDS src/*.cpp src/*.c)
add_executable(pixelwell ${GAME_SOURCES})

# Include dirs
target_include_directories(pixelwell PRIVATE 
    src
    ${tinyfiledialogs_SOURCE_DIR}
)

# Link
target_link_libraries(pixelwell PRIVATE
    SDL2::SDL2
    SDL2_image::SDL2_image
    SDL2_mixer::SDL2_mixer
    SDL2_ttf::SDL2_ttf
    spdlog::spdlog
    nlohmann_json::nlohmann_json
    glm::glm
    EnTT::EnTT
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
