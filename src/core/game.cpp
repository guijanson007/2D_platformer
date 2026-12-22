#include "core/game.h"

#include <algorithm>
#include <chrono>
#include <format>
#include "core/collision.h"
#include "core/components.h"
#include "core/typeList.h"

namespace Game
{
    Game::Game(IPlatform &platform) : Game(platform, std::random_device{}()) {}

    Game::Game(IPlatform &platform, std::uint32_t seed)
        : mPlatform(&platform), mMap(SCREEN_HEIGHT, TILE_SIZE), mRng(seed)
    {
        mGameState.initializeViewPort(static_cast<float>(SCREEN_WIDTH), static_cast<float>(SCREEN_HEIGHT));
        mMap.loadInto(mGameState, mAnimations);

        IRenderer &renderer = mPlatform->renderer();
        mBulletSize = renderer.getTextureSize(TextureId::Bullet).h;
        mBg2Size = renderer.getTextureSize(TextureId::Bg2);
        mBg3Size = renderer.getTextureSize(TextureId::Bg3);
        mBg4Size = renderer.getTextureSize(TextureId::Bg4);

        mPlatform->audio().playMusic(MusicId::Main, true);
    }

    void Game::start()
    {
        using Clock = std::chrono::steady_clock;
        auto previous = Clock::now();

        while (mRunning)
        {
            constexpr float MAX_DELTA_TIME = 0.05f;
            const auto current = Clock::now();
            const float rawDeltaTime = std::chrono::duration<float>(current - previous).count();
            previous = current;

            tick(std::min(rawDeltaTime, MAX_DELTA_TIME));
        }
    }

    void Game::tick(float deltaTime)
    {
        Event event;
        while ((event = mPlatform->pollEvent()).type != EventType::NoEvent)
        {
            handleEvent(event);
        }

        if (mRunning)
        {
            iterate(deltaTime);
        }
    }

    void Game::handleEvent(const Event &event)
    {
        switch (event.type)
        {
            case EventType::Quit:
                mRunning = false;
                break;
            case EventType::WindowResized:
            {
                const auto &resize = std::get<WindowResizeData>(event.payload);
                mPlatform->updateWindowSize(resize.width, resize.height);
                break;
            }
            case EventType::KeyDown:
            {
                const auto &keyData = std::get<KeyEventData>(event.payload);
                handleKeyInput(keyData.key, true, mGameState.player);
                break;
            }
            case EventType::KeyUp:
            {
                const auto &keyData = std::get<KeyEventData>(event.payload);
                handleKeyInput(keyData.key, false, mGameState.player);
                if (keyData.key == KeyInput::Escape)
                {
                    mGameState.debugMode = !mGameState.debugMode;
                }
                else if (keyData.key == KeyInput::ToggleFullscreen)
                {
                    mPlatform->toggleFullscreen();
                }
                break;
            }
            default:
                break;
        }
    }

    void Game::handleKeyInput(KeyInput key, bool keyDown, Player &player)
    {
        if (player.behaviour.data.state == PlayerState::idle || player.behaviour.data.state == PlayerState::running)
        {
            if (key == KeyInput::Jump && keyDown && player.body.grounded)
            {
                player.behaviour.data.state = PlayerState::jumping;
                player.body.grounded = false;
                player.body.velocity.y = -PLAYER_JUMP_SPEED;
            }
        }
    }

    void Game::pollInput()
    {
        mInputState.left = mPlatform->isKeyPressed(KeyInput::Left);
        mInputState.right = mPlatform->isKeyPressed(KeyInput::Right);
        mInputState.shoot = mPlatform->isKeyPressed(KeyInput::Shoot);
    }

    void Game::spawnBullet(const BulletSpawnRequest &req)
    {
        Bullet bullet{};
        bullet.behaviour.data.state = BulletState::moving;
        bullet.body.direction = req.direction;
        bullet.body.collider = RectF(0.0f, 0.0f, mBulletSize, mBulletSize);
        bullet.body.maxSpeedX = 1000.0f;
        bullet.animations = mAnimations.bulletAnims;
        bullet.sprite.currentAnimation = AnimationIndex::BulletMoving;

        constexpr int yVariation = 60;
        std::uniform_int_distribution<int> dist(0, yVariation - 1);
        const float yVelocity = static_cast<float>(dist(mRng)) - (yVariation / 2.0f);
        bullet.body.velocity = glm::vec2(req.velocity.x, yVelocity);

        constexpr float left = 4.0f;
        constexpr float right = 24.0f;
        const float t = (req.direction.x + 1.0f) / 2.0f;
        const float xOffset = left + (right * t);
        bullet.body.position = glm::vec2(req.position.x + xOffset, req.position.y + (TILE_SIZE / 2.0f) + 1.0f);

        bullet.sprite.texture = TextureId::Bullet;

        // Reuse an inactive slot if available
        for (Bullet &existing: mGameState.bullets)
        {
            if (existing.behaviour.data.state == BulletState::inactive)
            {
                existing = bullet;
                mPlatform->audio().playSound(SoundId::Shoot);
                return;
            }
        }

        mGameState.bullets.push_back(bullet);
        mPlatform->audio().playSound(SoundId::Shoot);
    }

    void Game::iterate(float deltaTime)
    {
        pollInput();
        CollisionContext collisionCtx{.sounds = mPendingSounds};
        UpdateContext ctx{
                .input = mInputState,
                .playerPosition = mGameState.player.body.position,
                .bulletSpawns = mPendingBullets,
        };

        updateAll<Player>(deltaTime, ctx, collisionCtx);
        ctx.playerPosition = mGameState.player.body.position;

        // flush bullets
        for (const BulletSpawnRequest &req: mPendingBullets)
        {
            spawnBullet(req);
        }
        mPendingBullets.clear();

        updateAll<Enemy>(deltaTime, ctx, collisionCtx);
        updateAll<Bullet>(deltaTime, ctx, collisionCtx);

        // flush sounds
        for (SoundId sound: mPendingSounds)
        {
            mPlatform->audio().playSound(sound);
        }
        mPendingSounds.clear();

        // Viewport and parallax
        Player &player = mGameState.player;
        mGameState.mapViewPort.x = player.body.position.x + (SPRITE_SIZE / 2.0f) - (mGameState.mapViewPort.w / 2.0f);
        updateParallax(player.body.velocity.x, mGameState.bg4Scroll, 0.075f, mBg4Size.w, deltaTime);
        updateParallax(player.body.velocity.x, mGameState.bg3Scroll, 0.150f, mBg3Size.w, deltaTime);
        updateParallax(player.body.velocity.x, mGameState.bg2Scroll, 0.3f, mBg2Size.w, deltaTime);

        render();
    }

    template<typename E>
    void Game::updateGrounded(E &entity)
    {
        const float feetY = entity.body.position.y + entity.body.collider.y + entity.body.collider.h;
        const RectF sensor(entity.body.position.x + entity.body.collider.x, feetY - 1.0f, entity.body.collider.w, 2.0f);
        constexpr float GROUND_TOLERANCE = 1.0f;

        bool foundGround = false;
        for (const Tile &tile: mGameState.tiles)
        {
            const RectF tileRect(tile.body.position.x + tile.body.collider.x,
                                 tile.body.position.y + tile.body.collider.y, tile.body.collider.w,
                                 tile.body.collider.h);

            if (RectF::intersect(sensor, tileRect).has_value() && tileRect.y >= feetY - GROUND_TOLERANCE &&
                tileRect.y <= feetY + GROUND_TOLERANCE)
            {
                foundGround = true;
                break;
            }
        }

        if (entity.body.grounded != foundGround)
        {
            entity.body.grounded = foundGround;
            if (foundGround)
            {
                if constexpr (requires { entity.behaviour.onLanded(); })
                {
                    entity.behaviour.onLanded();
                }
            }
        }
    }
    void Game::updateParallax(float xVelocity, float &scrollPos, float scrollFactor, float texWidth, float deltaTime)
    {
        scrollPos -= xVelocity * scrollFactor * deltaTime;
        if (texWidth > 0.0f)
        {
            while (scrollPos <= -texWidth)
            {
                scrollPos += texWidth;
            }
            while (scrollPos > 0.0f)
            {
                scrollPos -= texWidth;
            }
        }
    }

    void Game::render()
    {
        IRenderer &renderer = mPlatform->renderer();
        renderer.clear(Color{.r = 30, .g = 30, .b = 30, .a = 255});

        renderer.drawSprite(SpriteDrawParams{.texture = TextureId::Bg1});
        renderParallax(renderer, TextureId::Bg4, mGameState.bg4Scroll, mBg4Size);
        renderParallax(renderer, TextureId::Bg3, mGameState.bg3Scroll, mBg3Size);
        renderParallax(renderer, TextureId::Bg2, mGameState.bg2Scroll, mBg2Size);

        renderTiles(renderer, mGameState.backgroundTiles);

        for (const Tile &tile: mGameState.tiles)
        {
            renderEntity(renderer, tile.body, tile.sprite, tile.animations, static_cast<float>(TILE_SIZE),
                         static_cast<float>(TILE_SIZE));
        }

        renderEntity(renderer, mGameState.player.body, mGameState.player.sprite, mGameState.player.animations,
                     static_cast<float>(TILE_SIZE), static_cast<float>(TILE_SIZE));

        for (const Enemy &enemy: mGameState.enemies)
        {
            renderEntity(renderer, enemy.body, enemy.sprite, enemy.animations, static_cast<float>(TILE_SIZE),
                         static_cast<float>(TILE_SIZE));
        }

        for (const Bullet &bullet: mGameState.bullets)
        {
            if (bullet.behaviour.data.state != BulletState::inactive)
            {
                renderEntity(renderer, bullet.body, bullet.sprite, bullet.animations, bullet.body.collider.w,
                             bullet.body.collider.h);
            }
        }

        renderTiles(renderer, mGameState.foregroundTiles);

        if (mGameState.debugMode)
        {
            const std::string debugText = std::format("State: {}, Bullets: {}, Grounded: {}",
                                                      static_cast<int>(mGameState.player.behaviour.data.state),
                                                      mGameState.bullets.size(), mGameState.player.body.grounded);
            renderer.drawDebugText(5.0f, 5.0f, debugText, Color{.r = 255, .g = 255, .b = 255, .a = 255});
        }

        renderer.present();
    }

    void Game::renderParallax(IRenderer &renderer, TextureId texture, float scrollPos, SizeF texSize)
    {
        const RectF dst{scrollPos, 30.0f, texSize.w * 2.0f, texSize.h};
        renderer.drawTiled(texture, dst);
    }

    void Game::renderTiles(IRenderer &renderer, std::span<const Tile> tiles) const
    {
        for (const Tile &tile: tiles)
        {
            const SizeF texSize = renderer.getTextureSize(tile.sprite.texture);
            const RectF dst{tile.body.position.x - mGameState.mapViewPort.x,
                            tile.body.position.y - mGameState.mapViewPort.y, texSize.w, texSize.h};
            renderer.drawSprite(SpriteDrawParams{.texture = tile.sprite.texture, .dst = dst});
        }
    }

    void Game::renderEntity(IRenderer &renderer, const Body &body, const Sprite &sprite, const AnimationSet &animations,
                            float width, float height) const
    {
        const int animIdx = static_cast<int>(sprite.currentAnimation);
        const int frameIndex = (animIdx >= 0 && static_cast<size_t>(animIdx) < animations.size())
                                       ? animations[animIdx].currentFrame()
                                       : std::max(0, sprite.spriteFrame - 1);
        const float srcX = static_cast<float>(frameIndex) * width;

        SpriteDrawParams params{.texture = sprite.texture,
                                .src = RectF{srcX, 0.0f, width, height},
                                .dst = RectF{body.position.x - mGameState.mapViewPort.x,
                                             body.position.y - mGameState.mapViewPort.y, width, height},
                                .flipX = (body.direction.x < 0.0f),
                                .colorMod = sprite.shouldFlash
                                                    ? std::optional<ColorMod>{ColorMod{.r = 2.5f, .g = 1.0f, .b = 1.0f}}
                                                    : std::nullopt};
        renderer.drawSprite(params);

        if (mGameState.debugMode)
        {
            const RectF hitbox{body.position.x + body.collider.x - mGameState.mapViewPort.x,
                               body.position.y + body.collider.y - mGameState.mapViewPort.y, body.collider.w,
                               body.collider.h};
            renderer.drawFilledRect(hitbox, Color{.r = 255, .g = 0, .b = 0, .a = 150});
        }
    }

    template<class E>
    void Game::collide(E &e, CollisionContext &cctx)
    {
        forEachType(CollidableTypes{},
                    [&]<class T>()
                    {
                        if constexpr (CollisionPolicy<E, T>::enabled)
                        {
                            for (T &other: mGameState.getEntities<T>())
                            {
                                if constexpr (std::same_as<E, T>)
                                {
                                    if (&other == &e)
                                        continue;
                                } // Enemy vs itself
                                resolveCollision(e, other, cctx);
                            }
                        }
                    });
    }

    template<class E>
    void Game::updateAll(float dt, UpdateContext &ctx, CollisionContext &cctx)
    {
        for (E &e: mGameState.getEntities<E>())
        {
            if constexpr (requires { e.behaviour.isActive(); })
            {
                if (!e.behaviour.isActive())
                {
                    continue;
                }
            }

            if constexpr (std::same_as<E, Bullet>)
            {
                if (e.behaviour.data.state == BulletState::moving)
                {
                    const float relX = e.body.position.x - mGameState.mapViewPort.x;
                    const float relY = e.body.position.y - mGameState.mapViewPort.y;
                    if (relX < 0.0f || relX > mGameState.mapViewPort.w || relY < 0.0f ||
                        relY > mGameState.mapViewPort.h)
                    {
                        e.behaviour.data.state = BulletState::inactive;
                        continue;
                    }
                }
            }

            e.update(dt, ctx); // flash, anim, behaviour, physics

            if constexpr (std::same_as<E, Enemy>)
            {
                if (e.behaviour.data.state == EnemyState::dead)
                {
                    const int animIdx = static_cast<int>(e.sprite.currentAnimation);
                    if (animIdx >= 0 && static_cast<size_t>(animIdx) < e.animations.size() &&
                        e.animations[animIdx].isDone())
                    {
                        e.sprite.currentAnimation = AnimationIndex::None;
                        e.sprite.spriteFrame = 18;
                    }
                }
            }
            else if constexpr (std::same_as<E, Bullet>)
            {
                if (e.behaviour.data.state == BulletState::colliding)
                {
                    const int animIdx = static_cast<int>(e.sprite.currentAnimation);
                    if (animIdx >= 0 && static_cast<size_t>(animIdx) < e.animations.size() &&
                        e.animations[animIdx].isDone())
                    {
                        e.behaviour.data.state = BulletState::inactive;
                    }
                }
            }

            if constexpr (std::same_as<E, Bullet>)
            {
                if (e.behaviour.data.state == BulletState::moving)
                {
                    collide(e, cctx);
                }
            }
            else
            {
                collide(e, cctx);
            }

            if constexpr (std::same_as<typename E::PhysicsType, GroundedPhysics>)
            {
                updateGrounded(e);
            }
        }
    }
} // namespace Game
