#include "backend/sdl/sdl_renderer.h"

#include <array>
#include <format>
#include <stdexcept>
#include <string>
#include <utility>

namespace Backend::SDL
{
    SDLRenderer::SDLRenderer(UniqueRenderer renderer, int logicalWidth, int logicalHeight)
        : mRenderer(std::move(renderer))
    {
        if (!mRenderer)
        {
            throw std::runtime_error("SDLRenderer received null SDL_Renderer");
        }

        if (!SDL_SetRenderVSync(mRenderer.get(), true))
        {
            throw std::runtime_error(std::format("Error enabling VSync: {}", SDL_GetError()));
        }

        if (!SDL_SetRenderLogicalPresentation(mRenderer.get(), logicalWidth, logicalHeight,
                                              SDL_LOGICAL_PRESENTATION_LETTERBOX))
        {
            throw std::runtime_error(std::format("Error configuring logical presentation: {}", SDL_GetError()));
        }

        loadTextures();
    }

    void SDLRenderer::loadTexture(Game::TextureId id, const std::string &filepath)
    {
        SDL_Texture *raw = IMG_LoadTexture(mRenderer.get(), filepath.c_str());
        if (!raw)
        {
            throw std::runtime_error(std::format("Failed to load texture '{}': {}", filepath, SDL_GetError()));
        }

        SDL_SetTextureScaleMode(raw, SDL_SCALEMODE_NEAREST);
        mTextures[static_cast<size_t>(id)].reset(raw);
    }

    void SDLRenderer::loadTextures()
    {
        using Game::TextureId;

        loadTexture(TextureId::PlayerIdle, DATA_PATH "idle.png");
        loadTexture(TextureId::PlayerRun, DATA_PATH "run.png");
        loadTexture(TextureId::Brick, DATA_PATH "tiles/brick.png");
        loadTexture(TextureId::Grass, DATA_PATH "tiles/grass.png");
        loadTexture(TextureId::Ground, DATA_PATH "tiles/ground.png");
        loadTexture(TextureId::Panel, DATA_PATH "tiles/panel.png");
        loadTexture(TextureId::PlayerSlide, DATA_PATH "slide.png");
        loadTexture(TextureId::Bg1, DATA_PATH "bg/bg_layer1.png");
        loadTexture(TextureId::Bg2, DATA_PATH "bg/bg_layer2.png");
        loadTexture(TextureId::Bg3, DATA_PATH "bg/bg_layer3.png");
        loadTexture(TextureId::Bg4, DATA_PATH "bg/bg_layer4.png");
        loadTexture(TextureId::Bullet, DATA_PATH "bullet.png");
        loadTexture(TextureId::BulletHit, DATA_PATH "bullet_hit.png");
        loadTexture(TextureId::PlayerShoot, DATA_PATH "shoot.png");
        loadTexture(TextureId::PlayerRunShoot, DATA_PATH "shoot_run.png");
        loadTexture(TextureId::PlayerSlideShoot, DATA_PATH "slide_shoot.png");
        loadTexture(TextureId::Enemy, DATA_PATH "enemy.png");
        loadTexture(TextureId::EnemyHit, DATA_PATH "enemy_hit.png");
        loadTexture(TextureId::EnemyDie, DATA_PATH "enemy_die.png");
    }

    SDL_Texture *SDLRenderer::getTexture(Game::TextureId id) const
    {
        const auto index = static_cast<size_t>(id);
        if (index >= TEXTURE_COUNT || !mTextures[index])
        {
            throw std::out_of_range("Invalid or unloaded TextureId");
        }
        return mTextures[index].get();
    }

    void SDLRenderer::clear(Game::Color color)
    {
        SDL_SetRenderDrawColor(mRenderer.get(), color.r, color.g, color.b, color.a);
        SDL_RenderClear(mRenderer.get());
    }

    void SDLRenderer::present() { SDL_RenderPresent(mRenderer.get()); }

    void SDLRenderer::drawSprite(const Game::SpriteDrawParams &params)
    {
        SDL_Texture *tex = getTexture(params.texture);

        SDL_FRect srcRect{};
        SDL_FRect dstRect{};
        const SDL_FRect *srcPtr = nullptr;
        const SDL_FRect *dstPtr = nullptr;

        if (params.src.has_value())
        {
            srcRect = toSDLFRect(*params.src);
            srcPtr = &srcRect;
        }
        if (params.dst.has_value())
        {
            dstRect = toSDLFRect(*params.dst);
            dstPtr = &dstRect;
        }

        if (params.colorMod.has_value())
        {
            SDL_SetTextureColorModFloat(tex, params.colorMod->r, params.colorMod->g, params.colorMod->b);
        }

        const SDL_FlipMode flip = params.flipX ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
        if (flip == SDL_FLIP_NONE)
        {
            SDL_RenderTexture(mRenderer.get(), tex, srcPtr, dstPtr);
        }
        else
        {
            SDL_RenderTextureRotated(mRenderer.get(), tex, srcPtr, dstPtr, 0.0, nullptr, flip);
        }

        if (params.colorMod.has_value())
        {
            SDL_SetTextureColorModFloat(tex, 1.0f, 1.0f, 1.0f);
        }
    }

    void SDLRenderer::drawTiled(Game::TextureId texture, const Game::RectF &dst)
    {
        SDL_Texture *tex = getTexture(texture);
        SDL_FRect dstRect = toSDLFRect(dst);
        SDL_RenderTextureTiled(mRenderer.get(), tex, nullptr, 1.0f, &dstRect);
    }

    void SDLRenderer::drawFilledRect(const Game::RectF &rect, Game::Color color)
    {
        SDL_FRect sdlRect = toSDLFRect(rect);
        if (color.a < 255)
        {
            SDL_SetRenderDrawBlendMode(mRenderer.get(), SDL_BLENDMODE_BLEND);
        }
        SDL_SetRenderDrawColor(mRenderer.get(), color.r, color.g, color.b, color.a);
        SDL_RenderFillRect(mRenderer.get(), &sdlRect);
        if (color.a < 255)
        {
            SDL_SetRenderDrawBlendMode(mRenderer.get(), SDL_BLENDMODE_NONE);
        }
    }

    void SDLRenderer::drawDebugText(float x, float y, std::string_view text, Game::Color color)
    {
        // SDL needs a null-terminated string: copy into a stack buffer, truncating if necessary, to avoid allocating.
        std::array<char, 256> buffer{};
        text.copy(buffer.data(), buffer.size() - 1);

        SDL_SetRenderDrawColor(mRenderer.get(), color.r, color.g, color.b, color.a);
        SDL_RenderDebugText(mRenderer.get(), x, y, buffer.data());
    }

    Game::SizeF SDLRenderer::getTextureSize(Game::TextureId texture) const
    {
        SDL_Texture *tex = getTexture(texture);
        float w = 0.0f;
        float h = 0.0f;
        SDL_GetTextureSize(tex, &w, &h);
        return Game::SizeF{.w = w, .h = h};
    }
} // namespace Backend::SDL
