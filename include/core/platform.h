#pragma once

#include "core/assetIds.h"
#include "core/input.h"
#include "core/math.h"

#include <optional>
#include <string_view>

namespace Game
{
    struct SpriteDrawParams
    {
        TextureId texture = TextureId::PlayerIdle;
        std::optional<RectF> src = std::nullopt;
        std::optional<RectF> dst = std::nullopt;
        bool flipX = false;
        std::optional<ColorMod> colorMod = std::nullopt;
    };

    class IRenderer
    {
    public:
        virtual ~IRenderer() = default;

        IRenderer(const IRenderer &) = delete;
        IRenderer &operator=(const IRenderer &) = delete;
        IRenderer(IRenderer &&) = delete;
        IRenderer &operator=(IRenderer &&) = delete;

        virtual void clear(Color color) = 0;
        virtual void present() = 0;
        virtual void drawSprite(const SpriteDrawParams &params) = 0;
        virtual void drawTiled(TextureId texture, const RectF &dst) = 0;
        virtual void drawFilledRect(const RectF &rect, Color color) = 0;
        virtual void drawDebugText(float x, float y, std::string_view text, Color color) = 0;
        [[nodiscard]] virtual SizeF getTextureSize(TextureId texture) const = 0;

    protected:
        IRenderer() = default;
    };

    class IAudio
    {
    public:
        virtual ~IAudio() = default;

        IAudio(const IAudio &) = delete;
        IAudio &operator=(const IAudio &) = delete;
        IAudio(IAudio &&) = delete;
        IAudio &operator=(IAudio &&) = delete;

        virtual void playSound(SoundId sound) = 0;
        virtual void playMusic(MusicId music, bool loop = true) = 0;
        virtual void setMasterVolume(float gain) = 0;

    protected:
        IAudio() = default;
    };

    class IPlatform
    {
    public:
        virtual ~IPlatform() = default;

        IPlatform(const IPlatform &) = delete;
        IPlatform &operator=(const IPlatform &) = delete;
        IPlatform(IPlatform &&) = delete;
        IPlatform &operator=(IPlatform &&) = delete;

        [[nodiscard]] virtual IRenderer &renderer() = 0;
        [[nodiscard]] virtual IAudio &audio() = 0;
        [[nodiscard]] virtual Event pollEvent() = 0;
        [[nodiscard]] virtual bool isKeyPressed(KeyInput key) const = 0;
        virtual void toggleFullscreen() = 0;
        virtual void updateWindowSize(int width, int height) = 0;

    protected:
        IPlatform() = default;
    };
} // namespace Game
