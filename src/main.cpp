#include "backend/sdl/sdl_platform.h"
#include "core/game.h"

#include <cstdlib>
#include <exception>
#include <iostream>

int main()
{
    try
    {
        const Backend::SDL::WindowConfig config{
                .title = "Simple Game",
                .width = Game::SCREEN_WIDTH,
                .height = Game::SCREEN_HEIGHT,
                .logicalWidth = Game::SCREEN_WIDTH,
                .logicalHeight = Game::SCREEN_HEIGHT,
        };
        Backend::SDL::SDLPlatform platform(config);
        Game::Game gameApp(platform);
        gameApp.start();
        return EXIT_SUCCESS;
    }
    catch (const std::exception &e)
    {
        std::cerr << "Fatal error: " << e.what() << '\n';
        return EXIT_FAILURE;
    }
}
