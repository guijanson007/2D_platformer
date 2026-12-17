#include "backend/sdl/sdl_platform.h"

#include <format>
#include <stdexcept>

namespace Backend::SDL
{
    SDLPlatform::SdlInitGuard::SdlInitGuard()
    {
        if (!SDL_Init(SDL_INIT_VIDEO))
        {
            throw std::runtime_error(std::format("Error initializing SDL: {}", SDL_GetError()));
        }
    }

    SDLPlatform::SdlInitGuard::~SdlInitGuard() { SDL_Quit(); }

    SDLPlatform::SDLPlatform(const WindowConfig &config)
        : mKeys(SDL_GetKeyboardState(nullptr)), mWidth(config.width), mHeight(config.height)
    {
        SDL_Window *rawWindow = nullptr;
        SDL_Renderer *rawRenderer = nullptr;
        if (!SDL_CreateWindowAndRenderer(config.title.c_str(), mWidth, mHeight, SDL_WINDOW_RESIZABLE, &rawWindow,
                                         &rawRenderer) ||
            !rawWindow || !rawRenderer)
        {
            throw std::runtime_error(std::format("Error creating Window and Renderer: {}", SDL_GetError()));
        }

        mWindow.reset(rawWindow);
        mRenderer =
                std::make_unique<SDLRenderer>(UniqueRenderer(rawRenderer), config.logicalWidth, config.logicalHeight);
        mAudio = std::make_unique<SDLAudio>();
    }

    Game::Event SDLPlatform::pollEvent()
    {
        SDL_Event sdlEvent;
        while (SDL_PollEvent(&sdlEvent))
        {
            switch (sdlEvent.type)
            {
                case SDL_EVENT_QUIT:
                    return Game::Event{.type = Game::EventType::Quit, .payload = {}};
                case SDL_EVENT_WINDOW_RESIZED:
                    return Game::Event{.type = Game::EventType::WindowResized,
                                       .payload = Game::WindowResizeData{.width = sdlEvent.window.data1,
                                                                         .height = sdlEvent.window.data2}};
                case SDL_EVENT_KEY_DOWN:
                    return Game::Event{
                            .type = Game::EventType::KeyDown,
                            .payload = Game::KeyEventData{.key = keyInputFromSDLScancode(sdlEvent.key.scancode)}};
                case SDL_EVENT_KEY_UP:
                    return Game::Event{
                            .type = Game::EventType::KeyUp,
                            .payload = Game::KeyEventData{.key = keyInputFromSDLScancode(sdlEvent.key.scancode)}};
                default:
                    continue;
            }
        }
        return Game::Event{};
    }

    bool SDLPlatform::isKeyPressed(Game::KeyInput key) const
    {
        if (!mKeys)
        {
            return false;
        }

        switch (key)
        {
            case Game::KeyInput::Left:
                return mKeys[SDL_SCANCODE_A] || mKeys[SDL_SCANCODE_LEFT];
            case Game::KeyInput::Right:
                return mKeys[SDL_SCANCODE_D] || mKeys[SDL_SCANCODE_RIGHT];
            case Game::KeyInput::Jump:
                return mKeys[SDL_SCANCODE_SPACE];
            case Game::KeyInput::Shoot:
                return mKeys[SDL_SCANCODE_J];
            case Game::KeyInput::ToggleFullscreen:
                return mKeys[SDL_SCANCODE_F];
            case Game::KeyInput::Escape:
                return mKeys[SDL_SCANCODE_ESCAPE];
            case Game::KeyInput::None:
            default:
                return false;
        }
    }

    void SDLPlatform::toggleFullscreen()
    {
        mFullscreen = !mFullscreen;
        SDL_SetWindowFullscreen(mWindow.get(), mFullscreen);
    }

    void SDLPlatform::updateWindowSize(int width, int height)
    {
        mWidth = width;
        mHeight = height;
    }
} // namespace Backend::SDL
