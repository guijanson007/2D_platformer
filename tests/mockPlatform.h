#pragma once

#include "core/assetIds.h"
#include "core/input.h"
#include "core/math.h"
#include "core/platform.h"

#include <array>
#include <cstddef>
#include <string_view>

namespace Tests
{
    // Headless IRenderer: counts draw calls and reports the real sizes of the files under data/.
    class MockRenderer final : public Game::IRenderer
    {
    public:
        MockRenderer() = default;

        void clear(Game::Color /*color*/) override {}
        void present() override { ++presents; }
        void drawSprite(const Game::SpriteDrawParams & /*params*/) override { ++sprites; }
        void drawTiled(Game::TextureId /*texture*/, const Game::RectF & /*dst*/) override {}
        void drawFilledRect(const Game::RectF & /*rect*/, Game::Color /*color*/) override {}
        // Records only the length: reading the characters would be unsafe if a bad length were passed.
        void drawDebugText(float /*x*/, float /*y*/, std::string_view text, Game::Color /*color*/) override
        {
            debugTextLength = text.size();
        }

        [[nodiscard]] Game::SizeF getTextureSize(Game::TextureId texture) const override
        {
            switch (texture)
            {
                case Game::TextureId::Bullet:
                case Game::TextureId::BulletHit:
                    return {.w = 16.0f, .h = 4.0f};
                case Game::TextureId::Bg1:
                case Game::TextureId::Bg2:
                case Game::TextureId::Bg3:
                case Game::TextureId::Bg4:
                    return {.w = 512.0f, .h = 288.0f};
                default:
                    return {.w = 32.0f, .h = 32.0f};
            }
        }

        std::size_t presents = 0;
        std::size_t sprites = 0;
        std::size_t debugTextLength = 0; // of the most recent drawDebugText() call
    };

    // Headless IAudio: counts how often each sound was played.
    class MockAudio final : public Game::IAudio
    {
    public:
        MockAudio() = default;

        void playSound(Game::SoundId sound) override { ++soundCounts[static_cast<std::size_t>(sound)]; }
        void playMusic(Game::MusicId /*music*/, bool /*loop*/) override {}
        void setMasterVolume(float /*gain*/) override {}

        std::array<std::size_t, static_cast<std::size_t>(Game::SoundId::Count)> soundCounts{};
    };

    // Headless IPlatform driven by a script: held keys are set directly, events are queued.
    // Fixed-capacity storage so driving the mock never allocates (needed by the allocation tests).
    class MockPlatform final : public Game::IPlatform
    {
    public:
        MockPlatform() = default;

        [[nodiscard]] Game::IRenderer &renderer() override { return mRenderer; }
        [[nodiscard]] Game::IAudio &audio() override { return mAudio; }

        [[nodiscard]] Game::Event pollEvent() override
        {
            if (mEventHead == mEventTail)
            {
                mEventHead = 0;
                mEventTail = 0;
                return {};
            }
            return mEvents[mEventHead++];
        }

        [[nodiscard]] bool isKeyPressed(Game::KeyInput key) const override
        {
            return mHeld[static_cast<std::size_t>(key)];
        }

        void toggleFullscreen() override {}
        void updateWindowSize(int /*width*/, int /*height*/) override {}

        // --- scripting ---
        void setHeld(Game::KeyInput key, bool held) { mHeld[static_cast<std::size_t>(key)] = held; }
        void releaseAll() { mHeld.fill(false); }

        void pushKey(Game::KeyInput key, bool down)
        {
            pushEvent(Game::Event{.type = down ? Game::EventType::KeyDown : Game::EventType::KeyUp,
                                  .payload = Game::KeyEventData{.key = key}});
        }

        void pushEvent(const Game::Event &event)
        {
            if (mEventTail < mEvents.size())
            {
                mEvents[mEventTail++] = event;
            }
        }

        [[nodiscard]] const MockRenderer &mockRenderer() const { return mRenderer; }
        [[nodiscard]] const MockAudio &mockAudio() const { return mAudio; }

    private:
        MockRenderer mRenderer;
        MockAudio mAudio;
        std::array<bool, static_cast<std::size_t>(Game::KeyInput::None) + 1> mHeld{};
        std::array<Game::Event, 16> mEvents{};
        std::size_t mEventHead = 0;
        std::size_t mEventTail = 0;
    };
} // namespace Tests
