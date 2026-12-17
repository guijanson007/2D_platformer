#pragma once

#include "backend/sdl/sdl_common.h"
#include "core/platform.h"

#include <array>
#include <string>

namespace Backend::SDL
{
    class SDLRenderer final : public Game::IRenderer
    {
    public:
        SDLRenderer(UniqueRenderer renderer, int logicalWidth, int logicalHeight);
        ~SDLRenderer() override = default;

        SDLRenderer(const SDLRenderer &) = delete;
        SDLRenderer &operator=(const SDLRenderer &) = delete;
        SDLRenderer(SDLRenderer &&) = delete;
        SDLRenderer &operator=(SDLRenderer &&) = delete;

        void clear(Game::Color color) override;
        void present() override;
        void drawSprite(const Game::SpriteDrawParams &params) override;
        void drawTiled(Game::TextureId texture, const Game::RectF &dst) override;
        void drawFilledRect(const Game::RectF &rect, Game::Color color) override;
        void drawDebugText(float x, float y, std::string_view text, Game::Color color) override;
        [[nodiscard]] Game::SizeF getTextureSize(Game::TextureId texture) const override;

    private:
        static constexpr size_t TEXTURE_COUNT = static_cast<size_t>(Game::TextureId::Count);

        // mRenderer must be declared before mTextures so textures are destroyed
        // before the renderer.
        UniqueRenderer mRenderer;
        std::array<UniqueTexture, TEXTURE_COUNT> mTextures;

        void loadTextures();
        void loadTexture(Game::TextureId id, const std::string &filepath);
        [[nodiscard]] SDL_Texture *getTexture(Game::TextureId id) const;
    };
} // namespace Backend::SDL
