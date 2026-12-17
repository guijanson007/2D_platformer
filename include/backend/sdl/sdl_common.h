#pragma once

#include "core/input.h"
#include "core/math.h"

#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3_mixer/SDL_mixer.h>

#include <memory>

namespace Backend::SDL
{
    struct WindowDeleter
    {
        void operator()(SDL_Window *window) const noexcept
        {
            if (window)
            {
                SDL_DestroyWindow(window);
            }
        }
    };

    struct RendererDeleter
    {
        void operator()(SDL_Renderer *renderer) const noexcept
        {
            if (renderer)
            {
                SDL_DestroyRenderer(renderer);
            }
        }
    };

    struct TextureDeleter
    {
        void operator()(SDL_Texture *texture) const noexcept
        {
            if (texture)
            {
                SDL_DestroyTexture(texture);
            }
        }
    };

    struct MixerDeleter
    {
        void operator()(MIX_Mixer *mixer) const noexcept
        {
            if (mixer)
            {
                MIX_DestroyMixer(mixer);
            }
        }
    };

    struct AudioDeleter
    {
        void operator()(MIX_Audio *audio) const noexcept
        {
            if (audio)
            {
                MIX_DestroyAudio(audio);
            }
        }
    };

    struct TrackDeleter
    {
        void operator()(MIX_Track *track) const noexcept
        {
            if (track)
            {
                MIX_DestroyTrack(track);
            }
        }
    };

    using UniqueWindow = std::unique_ptr<SDL_Window, WindowDeleter>;
    using UniqueRenderer = std::unique_ptr<SDL_Renderer, RendererDeleter>;
    using UniqueTexture = std::unique_ptr<SDL_Texture, TextureDeleter>;
    using UniqueMixer = std::unique_ptr<MIX_Mixer, MixerDeleter>;
    using UniqueAudio = std::unique_ptr<MIX_Audio, AudioDeleter>;
    using UniqueTrack = std::unique_ptr<MIX_Track, TrackDeleter>;

    inline SDL_FRect toSDLFRect(const Game::RectF &rect) noexcept
    {
        return SDL_FRect{.x = rect.x, .y = rect.y, .w = rect.w, .h = rect.h};
    }

    // clang-format off
inline Game::KeyInput keyInputFromSDLScancode(SDL_Scancode scancode) noexcept
{
    switch (scancode)
    {
        case SDL_SCANCODE_LEFT:  case SDL_SCANCODE_A: return Game::KeyInput::Left;
        case SDL_SCANCODE_RIGHT: case SDL_SCANCODE_D: return Game::KeyInput::Right;
        case SDL_SCANCODE_SPACE:                      return Game::KeyInput::Jump;
        case SDL_SCANCODE_J:                          return Game::KeyInput::Shoot;
        case SDL_SCANCODE_F:                          return Game::KeyInput::ToggleFullscreen;
        case SDL_SCANCODE_ESCAPE:                     return Game::KeyInput::Escape;
        default:                                      return Game::KeyInput::None;
    }
}
    // clang-format on
} // namespace Backend::SDL
