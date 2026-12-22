#pragma once

#include "core/animation.h"
#include "core/gameObject.h"
#include "core/gameState.h"
#include "core/map.h"
#include "core/platform.h"

#include <cstdint>
#include <random>
#include <span>
#include <vector>

namespace Game
{
    constexpr int TILE_SIZE = 32;
    constexpr int SPRITE_SIZE = 32;
    constexpr int SCREEN_WIDTH = 640;
    constexpr int SCREEN_HEIGHT = 320;

    class Game
    {
    public:
        explicit Game(IPlatform &platform);
        // Deterministic RNG seed, for tests and replays.
        Game(IPlatform &platform, std::uint32_t seed);
        ~Game() = default;

        Game(const Game &) = delete;
        Game &operator=(const Game &) = delete;
        Game(Game &&) = delete;
        Game &operator=(Game &&) = delete;

        void start();
        // One frame: drain pending events, then simulate and render deltaTime seconds.
        void tick(float deltaTime);
        [[nodiscard]] bool isRunning() const { return mRunning; }
        [[nodiscard]] const GameState &state() const { return mGameState; }
        void pushLayer(const std::vector<GameObject> &layer, size_t layerIndex);

    private:
        IPlatform *mPlatform;
        GameState mGameState;
        AnimationLibrary mAnimations;
        Map mMap;
        std::mt19937 mRng;
        float mBulletSize = 0.0f;
        SizeF mBg2Size{};
        SizeF mBg3Size{};
        SizeF mBg4Size{};
        bool mRunning = true;

        void iterate(float deltaTime);
        void update(GameObject &obj, float deltaTime);
        static void updateParallax(float xVelocity, float &scrollPos, float scrollFactor, float texWidth,
                                   float deltaTime);
        void render();
        void renderObject(IRenderer &renderer, const GameObject &obj, float width, float height) const;
        void renderTiles(IRenderer &renderer, std::span<const GameObject> tiles) const;
        static void renderParallax(IRenderer &renderer, TextureId texture, float scrollPos, SizeF texSize);
        void handleEvent(const Event &event);
        static void handleKeyInput(KeyInput key, bool keyDown, GameObject &obj);
        void collisionResponse(const RectF &rectA, const RectF &rectB, RectF &rectC, GameObject &objA, GameObject &objB,
                               float deltaTime);
        void checkCollision(GameObject &a, GameObject &b, float deltaTime);
    };
} // namespace Game
