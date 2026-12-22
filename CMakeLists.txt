cmake_minimum_required(VERSION 4.3)

project(simple_game LANGUAGES CXX)

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
# No C++20 modules here; with Ninja + GCC, scanning adds flags to compile_commands.json that clang-tidy rejects.
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

# Default to Wayland on Linux; can be overridden with -DSDL_X11=ON
option(SDL_X11 "Enable SDL X11 video driver" OFF)
option(SIMPLE_GAME_WERROR "Treat compiler warnings as errors in project targets" OFF)
option(SIMPLE_GAME_TESTS "Build the game_core unit tests (game_core_tests)" ON)

# Disable image formats we don't need to reduce build time and dependencies
set(SDLIMAGE_AVIF OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_JXL OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_WEBP OFF CACHE BOOL "" FORCE)

# The SDL satellite libraries default to bundled codec sources on MSVC, but those submodules are not
# downloaded (GIT_SUBMODULES "" below). The built-in PNG, WAV and MP3 decoders cover every asset in use.
if (MSVC)
    set(SDLIMAGE_VENDORED OFF CACHE BOOL "" FORCE)
    set(SDLMIXER_VENDORED OFF CACHE BOOL "" FORCE)
endif()

include(FetchContent)

# Disable dependency tests/examples to keep builds fast
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLM_TEST_ENABLE OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    SDL3
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG        release-3.4.22
)

FetchContent_Declare(
    SDL3_image
    GIT_REPOSITORY https://github.com/libsdl-org/SDL_image.git
    GIT_TAG        release-3.4.10
    GIT_SUBMODULES ""  # bundled codec sources, unused while *_VENDORED is OFF
)

FetchContent_Declare(
    SDL3_mixer
    GIT_REPOSITORY https://github.com/libsdl-org/SDL_mixer.git
    GIT_TAG        release-3.2.6
    GIT_SUBMODULES ""  # bundled codec sources, unused while *_VENDORED is OFF
)

FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG        1.0.1
)

FetchContent_MakeAvailable(SDL3 SDL3_image SDL3_mixer glm)

# Core gameplay library: intentionally has NO dependency on SDL
add_library(game_core STATIC
    src/core/game.cpp
    src/core/map.cpp
)

target_include_directories(game_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_link_libraries(game_core PUBLIC
    glm::glm
)

# Application executable: composes game_core with the SDL3 backend
add_executable(simple_game
    src/main.cpp
    src/backend/sdl/sdl_audio.cpp
    src/backend/sdl/sdl_platform.cpp
    src/backend/sdl/sdl_renderer.cpp
)

target_compile_definitions(simple_game PRIVATE
    DATA_PATH="${CMAKE_CURRENT_SOURCE_DIR}/data/"
)

target_link_libraries(simple_game PRIVATE
    game_core
    SDL3::SDL3
    SDL3_image::SDL3_image
    SDL3_mixer::SDL3_mixer
)

if (MSVC)
    target_compile_options(game_core PRIVATE /W4)
    target_compile_options(simple_game PRIVATE /W4)
else()
    target_compile_options(game_core PRIVATE -Wall -Wextra)
    target_compile_options(simple_game PRIVATE -Wall -Wextra)
endif()

if (SIMPLE_GAME_WERROR)
    set_target_properties(game_core simple_game PROPERTIES
        COMPILE_WARNING_AS_ERROR ON
    )
endif()

# Unit tests: link only game_core (no SDL), drive it through the mock platform in tests/.
if (SIMPLE_GAME_TESTS)
    # doctest is header-only: SOURCE_SUBDIR points at a directory without a CMakeLists.txt so
    # FetchContent only downloads it and never runs doctest's own (old) CMake project.
    FetchContent_Declare(
        doctest
        GIT_REPOSITORY https://github.com/doctest/doctest.git
        GIT_TAG        v2.5.3
        SOURCE_SUBDIR  _header_only
    )
    FetchContent_MakeAvailable(doctest)

    add_executable(game_core_tests
        tests/test_allocations.cpp
        tests/test_main.cpp
        tests/test_simulation.cpp
    )

    target_include_directories(game_core_tests SYSTEM PRIVATE "${doctest_SOURCE_DIR}")
    target_include_directories(game_core_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/tests")
    target_compile_definitions(game_core_tests PRIVATE
        GOLDEN_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/golden"
    )
    target_link_libraries(game_core_tests PRIVATE game_core)

    if (MSVC)
        target_compile_options(game_core_tests PRIVATE /W4)
    else()
        target_compile_options(game_core_tests PRIVATE -Wall -Wextra)
    endif()
    if (SIMPLE_GAME_WERROR)
        set_target_properties(game_core_tests PROPERTIES COMPILE_WARNING_AS_ERROR ON)
    endif()

    enable_testing()
    add_test(NAME game_core_tests COMMAND game_core_tests)
endif()
