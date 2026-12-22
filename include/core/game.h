#pragma once

#include "core/animation.h"
#include "core/entity.h"
#include "core/gameState.h"
#include "core/map.h"
#include "core/platform.h"
#include "core/policies.h"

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

    private:
        IPlatform *mPlatform;
        GameState mGameState;
        AnimationLibrary mAnimations;
        Map mMap;
        std::mt19937 mRng;
        std::vector<SoundId> mPendingSounds;
        InputState mInputState{};
        std::vector<BulletSpawnRequest> mPendingBullets;

        float mBulletSize = 0.0f;
        SizeF mBg2Size{};
        SizeF mBg3Size{};
        SizeF mBg4Size{};
        bool mRunning = true;

        void iterate(float deltaTime);
        void pollInput();
        void spawnBullet(const BulletSpawnRequest &req);
        void resolveCollisions();

        static void resolveStaticCollision(Body &dynamicBody, const Body &staticBody, const RectF &overlap);
        void updateGrounded(Body &body) const;

        static void updateParallax(float xVelocity, float &scrollPos, float scrollFactor, float texWidth,
                                   float deltaTime);

        void render();
        void renderEntity(IRenderer &renderer, const Body &body, const Sprite &sprite, const AnimationSet &animations,
                          float width, float height) const;
        void renderTiles(IRenderer &renderer, std::span<const Tile> tiles) const;
        static void renderParallax(IRenderer &renderer, TextureId texture, float scrollPos, SizeF texSize);

        void handleEvent(const Event &event);
    };
} // namespace Game
