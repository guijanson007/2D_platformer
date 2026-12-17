#pragma once

#include "backend/sdl/sdl_audio.h"
#include "backend/sdl/sdl_common.h"
#include "backend/sdl/sdl_renderer.h"
#include "core/platform.h"

#include <memory>
#include <string>

namespace Backend::SDL
{
    struct WindowConfig
    {
        std::string title = "SDL Window";
        int width = 640;
        int height = 320;
        int logicalWidth = 640;
        int logicalHeight = 320;
    };

    class SDLPlatform final : public Game::IPlatform
    {
    public:
        explicit SDLPlatform(const WindowConfig &config = {});
        ~SDLPlatform() override = default;

        SDLPlatform(const SDLPlatform &) = delete;
        SDLPlatform &operator=(const SDLPlatform &) = delete;
        SDLPlatform(SDLPlatform &&) = delete;
        SDLPlatform &operator=(SDLPlatform &&) = delete;

        [[nodiscard]] Game::IRenderer &renderer() override { return *mRenderer; }
        [[nodiscard]] Game::IAudio &audio() override { return *mAudio; }
        [[nodiscard]] Game::Event pollEvent() override;
        [[nodiscard]] bool isKeyPressed(Game::KeyInput key) const override;
        void toggleFullscreen() override;
        void updateWindowSize(int width, int height) override;

    private:
        struct SdlInitGuard
        {
            SdlInitGuard();
            ~SdlInitGuard();
            SdlInitGuard(const SdlInitGuard &) = delete;
            SdlInitGuard &operator=(const SdlInitGuard &) = delete;
            SdlInitGuard(SdlInitGuard &&) = delete;
            SdlInitGuard &operator=(SdlInitGuard &&) = delete;
        };

        // Declaration order guarantees teardown: audio & renderer -> window -> SDL_Quit
        SdlInitGuard mSdlGuard;
        UniqueWindow mWindow;
        std::unique_ptr<SDLRenderer> mRenderer;
        std::unique_ptr<SDLAudio> mAudio;
        const bool *mKeys = nullptr;
        int mWidth = 0;
        int mHeight = 0;
        bool mFullscreen = false;
    };
} // namespace Backend::SDL
