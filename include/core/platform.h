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
    std::optional<RectF> src{};
    std::optional<RectF> dst{};
    bool flipX = false;
    std::optional<ColorMod> colorMod{};
};

class IRenderer
{
  public:
    virtual ~IRenderer() = default;

    virtual void clear(Color color) = 0;
    virtual void present() = 0;
    virtual void drawSprite(const SpriteDrawParams &params) = 0;
    virtual void drawTiled(TextureId texture, const RectF &dst) = 0;
    virtual void drawFilledRect(const RectF &rect, Color color) = 0;
    virtual void drawDebugText(float x, float y, std::string_view text,
                               Color color) = 0;
    [[nodiscard]] virtual SizeF getTextureSize(TextureId texture) const = 0;
};

class IAudio
{
  public:
    virtual ~IAudio() = default;

    virtual void playSound(SoundId sound) = 0;
    virtual void playMusic(MusicId music, bool loop = true) = 0;
    virtual void setMasterVolume(float gain) = 0;
};

class IPlatform
{
  public:
    virtual ~IPlatform() = default;

    [[nodiscard]] virtual IRenderer &renderer() = 0;
    [[nodiscard]] virtual IAudio &audio() = 0;
    [[nodiscard]] virtual Event pollEvent() = 0;
    [[nodiscard]] virtual bool isKeyPressed(KeyInput key) const = 0;
    virtual void toggleFullscreen() = 0;
    virtual void updateWindowSize(int width, int height) = 0;
};
} // namespace Game
